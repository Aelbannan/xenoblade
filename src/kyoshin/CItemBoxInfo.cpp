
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
#include <types.h>
#include "kyoshin/CItemBoxGrid.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"

#include "kyoshin/MenuUtil.hpp"

static const char itemBoxRankE[] = "percent_E"; // name-guess
static const char itemBoxRankD[] = "percent_D";
static const char itemBoxRankC[] = "percent_C";
static const char itemBoxRankB[] = "percent_B";
static const char itemBoxRankA[] = "percent_A";
static const char itemBoxRankS[] = "percent_S";

CColorS10 itemBoxInfo_labelNeutralBlack(0);
CColorS10 itemBoxInfo_labelNeutralWhite(0);
CColorS10 itemBoxInfo_labelUpBlack(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_labelUpWhite(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_labelDownBlack(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_labelDownWhite(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_labelSpecialBlack(0x1f, 0xb0, 0x1a, 0);
CColorS10 itemBoxInfo_labelSpecialWhite(0x1f, 0xb0, 0x1a, 0);
CColorS10 itemBoxInfo_valueNeutralBlack(0);
CColorS10 itemBoxInfo_valueNeutralWhite(0);
CColorS10 itemBoxInfo_valueUpBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueUpWhite(0x25, 0x8a, 0xce, 0);
CColorS10 itemBoxInfo_valueDownBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueDownWhite(0xd2, 0x28, 0x14, 0);
CColorS10 itemBoxInfo_valueSpecialBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_valueSpecialWhite(0x1f, 0xa6, 0x1a, 0);
CColorS10 itemBoxInfo_slotLabelBlack(0);
CColorS10 itemBoxInfo_slotLabelWhite(0);
CColorS10 itemBoxInfo_slotValueBlack(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_slotValueWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_nameLabelBlack(0);
CColorS10 itemBoxInfo_nameLabelWhite(0);
CColorS10 itemBoxInfo_nameValueBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_nameValueWhite(0x80, 0x80, 0x80, 0);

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
#include <new>
#include "kyoshin/CUICfManager.hpp"

namespace nw4r { namespace lyt { class Layout; class DrawInfo; class AnimTransform; } }

// Text of an item's effect: $1 in the caption stands for the value, $2 for the chance at
// the item's rank (columns percent_E to percent_S).
char* CItemBoxPage::GetItemName(u8 index) {
    if (index >= 12) return nullptr;
    BdatHeader* skills;
    u16 item_id = mItemIds[index];
    if (item_id == 0) return nullptr;
    u8 category = mRanks[index];
    s16 val = mValues[index];
    skills = ::cf::CfBdat::spBtlSkillListFileData;
    char buf[0x20];
    sprintf(buf, "%d", val);
    u8 fmt = BdatGetU8Direct(skills, "rvs_type", item_id);
    char* name = BdatGetStrDirect(skills, "rvs_caption", item_id);
    sprintf(mText.mName, "%s", name);
    bool spaced = IsPercentSpacedLanguage();
    char* scan = mText.mName;
    while (*scan) {
        if (*scan == '$') {
            char coloredText[0x20];
            memset(coloredText, 0, sizeof(coloredText));
            switch (*++scan) {
            case '1':
                scan++;
                switch (fmt) {
                    case CItemBoxGemRec::VALUE_NUMBER: sprintf(coloredText, "<col=red>%s<col=def>", buf); break;
                    case CItemBoxGemRec::VALUE_NUMBER_2: sprintf(coloredText, "<col=red>%s<col=def>", buf); break;
                    case CItemBoxGemRec::VALUE_PERCENT:
                        if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def>", buf);
                        else sprintf(coloredText, "<col=red>%s%%<col=def>", buf);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def>", buf);
                        else sprintf(coloredText, "<col=red>%s%%<col=def>", buf);
                        break;
                }
                break;
            case '2': {
                scan++;
                const char* columns[7] = {
                    "", itemBoxRankE, itemBoxRankD, itemBoxRankC, itemBoxRankB, itemBoxRankA, itemBoxRankS
                };
                u8 r = BdatGetU8Direct(skills, columns[category], item_id);
                if (spaced) sprintf(coloredText, "<col=red>%d %%<col=def>", r);
                else sprintf(coloredText, "<col=red>%d%%<col=def>", r);
                break;
            }
            }
            // Put the text in place of the two-character tag.
            u32 len = 0;
            while (coloredText[len++] != '\0') {}
            char tailBuf[0x80];
            sprintf(tailBuf, "%s", scan);
            scan -= 2;
            sprintf(scan, "%s", coloredText);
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

// name-guess: the id of an item, 0 when there is none or its entry is empty.
static inline u32 GetFilledItemId(const CItemData* item) {
    return (item != nullptr && item->mBits != 0) ? item->mWord.mId : 0;
}

CItemBoxInfo::CItemBoxInfo(u8 kind, u16 mode)
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAcc(nullptr), mTexArcResAcc(nullptr), mpLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mHpValue(nullptr), mHpLabel(nullptr), mMaxHpValue(nullptr), mHpSeparator(nullptr), mStrengthValue(nullptr),
      mStrengthLabel(nullptr), mAgilityValue(nullptr), mAgilityLabel(nullptr), mEtherValue(nullptr), mEtherLabel(nullptr),
      mAttackValue(nullptr), mAttackLabel(nullptr), mDefenseValue(nullptr), mDefenseLabel(nullptr), mEtherDefenseValue(nullptr),
      mEtherDefenseLabel(nullptr), mCritRateValue(nullptr), mCritRateLabel(nullptr), mGuardRateValue(nullptr), mGuardRateLabel(nullptr),
      mActive(0), mState(0), mReady(0), mIdle(1),
      mKind(kind), mNpcId(mode), mShowItem(0) {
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
    CFileHandle* layoutHandle = CDeviceFile::readFile(handle, "menu/jp/ItemBoxInfo.arc", this, 0, 0);
    mArcFile = layoutHandle;
    CDeviceFile::setHandleTailAlloc(layoutHandle);
    handle = mtl::MemManager::getHandleMEM2();
    CFileHandle* iconHandle = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
    mIconFile = iconHandle;
    CDeviceFile::setHandleTailAlloc(iconHandle);
}

void CItemBoxInfo::UpdateAnims() {
    if (mActive != 0) {
        switch (mState) {
            case STATE_OPENING: StepOpening(); break;
            case STATE_OPENING_INFO: StepOpeningInfo(); break;
            case STATE_CLOSING_INFO: StepClosingInfo(); break;
            case STATE_CLOSING: StepClosing(); break;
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
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    mActive = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    mAnimIn = nullptr;
    mAnimInfoIn = nullptr;
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mTexArcResAcc);
    mArcResAcc = nullptr;
    mTexArcResAcc = nullptr;
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
}
u32 CItemBoxInfo::IsReady() {
    return mReady;
}

void CItemBoxInfo::Open() {
    if (mState != STATE_CLOSED) return;
    mState = STATE_OPENING;
    mIdle = 0;
    ShowMembers();
}

void CItemBoxInfo::Close() {
    if (mState == STATE_OPEN) {
        mState = STATE_CLOSING_INFO;
        mIdle = 0;
    }
}

// Shows the values that belong to the kind of the item and hides the others.
void CItemBoxInfo::ShowPanes(u16 category) {
    mpLayout->GetRootPane()->FindPaneByName("nul_para_01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_30", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_50", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_60", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_80", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_para_700", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_eth", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_infbcln01", true)->SetVisible(false);
    mpLayout->GetRootPane()->FindPaneByName("nul_infbcln700", true)->SetVisible(false);
    if (mKind == KIND_EQUIP) {
        if (mShowItem == 0) {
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

// Fills the box for an item. In the equipment menu the first parameter is the slot of the member (CEquipChange packs
// it), else it is the number of the item.
void CItemBoxInfo::SetItem(u16 itemOrTarget, CItemData* data, u32 canEquip) {
    mPage.Clear();
    if (mKind == KIND_EQUIP) {
        ShowMemberStats(itemOrTarget, data, canEquip);
    }
    CItemData* item = data != nullptr ? data : nullptr;
    u16 id = item != nullptr ? item->mWord.mId : 0;
    u16 slot = mKind == KIND_EQUIP ? id : itemOrTarget;
    int kind = (u8)BdatGetItemType(slot);
    if (item != nullptr && (item->isDropCrystal() || item->isMadeCrystal())) {
        kind = ITEM_KIND_CRYSTAL;
    }
    switch (kind) {
    case ITEM_KIND_WEAPON:
        ShowWeapon(slot, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_GEM:
        ShowGem(slot, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        ShowArmour(slot, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_CRYSTAL:
        ShowCrystal(slot, data);
        break;
    case ITEM_KIND_COLLECT:
        ShowCollectable(slot);
        break;
    case ITEM_KIND_ARTS:
        ShowArtsBook(slot);
        break;
    default:
        ClearWeapon();
        ClearArmour();
        ClearGemSlots();
        ClearArtsBook();
        ClearGem();
        ClearCollectable();
        ClearCrystal();
        break;
    }
    char* label = BdatGetStrByTableKey("MNU_item", "name", 3);
    ml::FixStr<32> text;
    text.format("%d%s", CItemBlock::getMoney(), label);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                  text.c_str(), nullptr);
}

void CItemBoxInfo::SetNamedText(int index, char* text) {
    char buf[0x20];
    sprintf(buf, "txt_excange%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, text, nullptr);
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
    if (mpLayout != nullptr) {
        setLayoutTextBoxNumber(mpLayout, "txt_scnd01", count);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd03", total);
    }
}

void CItemBoxInfo::ShowCounts(bool visible) {
    if (mpLayout == nullptr) return;
    nw4r::lyt::Pane* child = mpLayout->GetRootPane();
    nw4r::lyt::Pane* result = child->FindPaneByName("nul_scnd", true);
    result->SetVisible(visible);
}

void CItemBoxInfo::StepOpening() {
    float frameStep = 1.0f;
    if (advanceAnimTransform(mAnimIn, frameStep) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = STATE_OPENING_INFO;
    }
}

void CItemBoxInfo::StepOpeningInfo() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = STATE_OPEN;
        mIdle = 1;
    }
}

void CItemBoxInfo::StepClosingInfo() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = STATE_CLOSING;
    }
}

void CItemBoxInfo::StepClosing() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = STATE_CLOSED;
    }
}

CItemBoxWeaponRec CItemBoxInfo::BuildWeaponRec(u16 itemId) {
    BdatHeader* global = ::cf::CfBdat::getItmWpnList();
    BdatGetItemType(itemId);
    u16 id = BdatGetItemId(itemId);
    CItemBoxWeaponRec rec;
    rec.damageLow = BdatGetU16Direct(global, "dmg_low", id);
    rec.damageHigh = BdatGetU16Direct(global, "dmg_hi", id);
    rec.defense = BdatGetU8Direct(global, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(global, "arm_eth", id);
    rec.critRate = BdatGetU8Direct(global, "att_lev", id);
    rec.interval = BdatGetU8Direct(global, "speed", id) / 10.0f;
    rec.guardRate = BdatGetU8Direct(global, "grd_rate", id);
    if (BdatGetU8Direct(global, "flag", id) & 4) {
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        u16 level = lookup->getTableLevel();
        rec.damageLow = 1.4f * (f32)(rec.damageLow * level);
        u32 tableLevel = lookup->getTableLevel();
        rec.damageHigh = (s16)(1.5f * (f32)(rec.damageHigh * (u16)tableLevel));
        if (rec.damageLow >= 999) rec.damageLow = 999;
        if (rec.damageHigh >= 999) rec.damageHigh = 999;
    }
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 slot = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "equip_pc%d", (u8)slot);
        // Member 11 may use weapon 0x4C although the table does not say so.
        rec.flags[0][(u8)i] = BdatGetU8Direct(global, buf, id) != 0;
        if ((u8)slot == 0xb && id == 0x4c) rec.flags[0][(u8)i] = 1;
        if (rec.flags[0][(u8)i] == 0) continue;
        rec.interval += getAttackInterval((u8)slot);
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[5]);
        if (item == nullptr || item->mBits == 0) continue;
        u32 cat = BdatGetItemId(item->mWord.mId);
        u16 oldDamageLow = BdatGetU16Direct(global, "dmg_low", cat);
        u16 oldDamageHigh = BdatGetU16Direct(global, "dmg_hi", cat);
        f32 ratio = (f32)(BdatGetU8Direct(global, "speed", cat) / 10.0f);
        f32 slotRatio = calcDamageRate((u32)oldDamageLow, (u32)oldDamageHigh, 0, ratio);
        u8 armPhy = BdatGetU8Direct(global, "arm_phy", cat);
        u8 armEth = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.damageRate > slotRatio) rec.flags[1][(u8)i] = 1;
        else if (rec.damageRate < slotRatio) rec.flags[1][(u8)i] = 2;
        else rec.flags[1][(u8)i] = 0;
        if (rec.defense > armPhy) rec.flags[2][(u8)i] = 1;
        else if (rec.defense < armPhy) rec.flags[2][(u8)i] = 2;
        else rec.flags[2][(u8)i] = 0;
        if (rec.etherDefense > armEth) rec.flags[3][(u8)i] = 1;
        else if (rec.etherDefense < armEth) rec.flags[3][(u8)i] = 2;
        else rec.flags[3][(u8)i] = 0;
    }
    rec.damageRate = calcDamageRate((u16)rec.damageLow, (u16)rec.damageHigh, 0, rec.interval);
    return rec;
}
CItemBoxArmourRec CItemBoxInfo::BuildArmourRec(u16 item) {
    CItemBoxArmourRec rec;
    if (item == 0) {
        memset(&rec, 0, 0x1C);
        return rec;
    }
    BdatHeader* global = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.defense = BdatGetU8Direct(global, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(global, "arm_eth", id);
    rec.weight = BdatGetU8Direct(global, "eva_rate", id);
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
        if (equipped == nullptr || equipped->mBits == 0) continue;
        u32 cat = BdatGetItemId(equipped->mWord.mId);
        u8 oldDefense = BdatGetU8Direct(global, "arm_phy", cat);
        u8 oldEtherDefense = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.defense > oldDefense) rec.defenseChange[(u8)i] = 1;
        else if (rec.defense < oldDefense) rec.defenseChange[(u8)i] = 2;
        else rec.defenseChange[(u8)i] = 0;
        if (rec.etherDefense > oldEtherDefense) rec.etherDefenseChange[(u8)i] = 1;
        else if (rec.etherDefense < oldEtherDefense) rec.etherDefenseChange[(u8)i] = 2;
        else rec.etherDefenseChange[(u8)i] = 0;
    }
    return rec;
}
CItemBoxGemRec CItemBoxInfo::BuildGemRec(u16 itemId, CItemData* data) {
    u16 cat;
    u32 wide;
    CItemData* item = data != nullptr ? data : nullptr;
    BdatHeader* skillList = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == nullptr) {
        BdatGetItemType(itemId);
    }
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        cat = inst->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u32 count;
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        count = (u16)inst->getRank(item);
    } else {
        count = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxGemRec rec;
    rec.rank = (u8)count;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)count - 1));
    char* noValueText = BdatGetStrByTableKey("MNU_shop", "name", 0xf);
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", noValueText);
    }
    rec.valueType = BdatGetU8Direct(skillList, "rvs_type", (u16)cat);
    rec.element = BdatGetU8Direct(skillList, "atr_type", (u16)cat);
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
            BdatGetStrDirect(skillList, "rvs_caption", (u16)cat));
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
                    case CItemBoxGemRec::VALUE_NUMBER: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxGemRec::VALUE_NUMBER_2: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxGemRec::VALUE_PERCENT:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                // The other way round than in GetItemName, so the chance is that of another rank. Nobody shows this text.
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 r = BdatGetU8Direct(skillList, labels[rec.rank], (u16)cat);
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

CItemBoxCollectRec CItemBoxInfo::BuildCollectRec(u16 item) {
    BdatHeader* tbl = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(item);
    u16 cat = BdatGetItemId(item);
    CItemBoxCollectRec r;
    r.type = BdatGetU8Direct(tbl, "type", cat);
    r.typeName = BdatGetStrByTableKey("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", cat);
    if (r.mapId == 0x1A) {
        r.mapName = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxArtsBookRec CItemBoxInfo::BuildArtsBookRec(u16 item) {
    BdatHeader* global = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    CItemBoxArtsBookRec rec;
    rec.category = BdatGetU8Direct(global, "memory_type", id);
    u8 count = BdatGetU8Direct(global, "pc_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 a = getPartyPcId(i);
        rec.selected[(u8)i] = a == (u8)count;
    }
    u8 key = BdatGetU8Direct(global, "get_arts", id);
    u8 val = BdatGetU8ByTableKey("pc_arts", "idx", (u8)key);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)count);
    u8 cat = (u8)lookup->getWeaponType();
    rec.learned = false;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[val];
    switch (rec.category) {
        case CItemBoxArtsBookRec::BOOK_LEARN: if (entry->mLevel != 0) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT: if ((entry->mFlags >> 7) & 1) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH: if ((entry->mFlags >> 6) & 1) rec.learned = true; break;
    }
    return rec;
}
CItemBoxCrystalRec1 CItemBoxInfo::BuildCrystalRec(u16 item, CItemData* data) {
    CItemData* p;
    if (data != nullptr)
        p = data;
    else
        p = nullptr;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = p->getImpl()->getRank(p);
    CItemBoxCrystalRec1 rec;
    rec.rank = rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 n = (u16)p->getImpl()->getSlotSkillId(p, (u8)i);
        if ((s32)n > 0) {
            rec.names[rec.count] =
                BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", n);
            rec.values[rec.count] = p->getImpl()->getSlotSkillValue(p, (u8)i);
            rec.skillIds[rec.count] = n;
            rec.count++;
        }
    }
    return rec;
}
// Values of a weapon and the members that can use it.
void CItemBoxInfo::ShowWeapon(u16 itemId, CItemData* data, u32 equipTarget) {
    ClearWeapon();
    CItemBoxWeaponRec local = BuildWeaponRec(itemId);
    ml::FixStr<32> text;
    text.format("%d%s%d", local.damageLow, BdatGetStrByTableKey("MNU_item", "name", 0xb), local.damageHigh);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", text.mString, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", local.defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", local.etherDefense);
    char* critPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* critSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (local.critRate != 0) {
        text.format("%s%d%s", critPrefix, local.critRate, critSuffix);
    } else {
        text.format("%d%s", local.critRate, critSuffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", text.mString, nullptr);
    char* guardPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* guardSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (local.guardRate != 0) {
        text.format("%s%d%s", guardPrefix, local.guardRate, guardSuffix);
    } else {
        text.format("%d%s", local.guardRate, guardSuffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", text.mString, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = local.flags[0][(u8)i];
        u32 color = flag != 0 ? 0xFFFFFFFF : 0x777777FF;
        char paneName[0x20];
        sprintf(paneName, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, paneName, color);
        // Only the alpha of the highlight colours.
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && data != nullptr) {
            u8 slot = (u8)getPartyPcId((u8)i);
            if (slot != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[5]);
                if (item != nullptr && item->mBits != 0 && data == item) {
                    char label[0x20];
                    sprintf(label, "pic_eq%02d", (u8)i + 1);
                    u8 otherSlot = getPartyPcId((equipTarget >> 8) & 0xFF);
                    TPLPalette* tex;
                    if ((s32)slot == (s32)otherSlot) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                    } else {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                    }
                    if (tex == nullptr) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                    }
                    if (tex != nullptr) {
                        PaneSetTexPaletteByName(mpLayout, label, tex);
                    }
                }
            }
        }
    }
    ShowGemSlots(itemId, data);
}

// Values of a piece of armour and the members that can wear it.
void CItemBoxInfo::ShowArmour(u16 itemId, CItemData* record, u32 equipTarget) {
    ClearArmour();
    CItemBoxArmourRec flags = BuildArmourRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", flags.defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", flags.etherDefense);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", flags.weight);
    BdatHeader* equipList = ::cf::CfBdat::spItmEquipListFileData;
    u8 armType = BdatGetU8Direct(equipList, "arm_type", BdatGetItemId(itemId));
    char* armTypeName;
    switch (armType) {
        case ARM_TYPE_HEAVY: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x32); break;
        case ARM_TYPE_MEDIUM: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x31); break;
        case ARM_TYPE_LIGHT: armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x30); break;
        case 4: case 5: case 6: case 7: case 8:
        case 9: case 10: case 11: case 12: case 13:
            armTypeName = BdatGetStrByTableKey("MNU_item", "name", 0x2e); break;
        default: armTypeName = nullptr; break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", armTypeName, nullptr);
    char* artsTypeName = nullptr;
    switch (armType) {
        case 4: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x77); break;
        case 5: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x78); break;
        case 6: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x79); break;
        case 7: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7a); break;
        case 8: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7b); break;
        case 9: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7c); break;
        case 10: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7d); break;
        case 11: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7e); break;
        case 12: artsTypeName = BdatGetStrByTableKey("pc_arts", "name", 0x7f); break;
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", artsTypeName, nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotLabelBlack, &itemBoxInfo_slotLabelWhite);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = flags.equipable[(u8)i];
        u32 color = flag != 0 ? 0xFFFFFFFF : 0x777777FF;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, buf, color);
        GXColorS10 dimA;
        dimA.r = dimA.g = dimA.b = 0;
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane =
            mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* mat = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                mat->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag == 0 || record == nullptr) continue;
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
        if (r == nullptr || r->mBits == 0 || record != r) continue;
        char buf2[0x20];
        sprintf(buf2, "pic_eq%02d", (u8)i + 1);
        int curSlot = getPartyPcId((equipTarget >> 8) & 0xFF);
        TPLPalette* tex;
        if (slot == (u8)curSlot) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
        } else {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
        }
        if (tex == nullptr) {
            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        }
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf2, tex);
        }
    }
    ShowGemSlots(itemId, record);
}
// The gem slots of a weapon or a piece of armour: of the item itself, or by the table when only its number is given.
void CItemBoxInfo::ShowGemSlots(u16 itemId, CItemData* record) {
    ml::FixStr<32> text;
    ClearGemSlots();
    record = record != nullptr ? record : nullptr;
    if (record != nullptr && record->mBits != 0) {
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
                tex = nullptr;
                s16 gemId = (s16)record->getImpl()->getSlotGemId(record, (u8)i);
                if (gemId != -1) {
                    CItemData* rec = CItemBlock::getKindItem(ITEM_KIND_GEM, gemId);
                    CItemBoxGemRec rec2 = BuildGemRec(rec->mWord.mId, rec);
                    switch (rec2.element) {
                    case cf::ELEMENT_NONE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", nullptr));
                        break;
                    case cf::ELEMENT_FIRE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", nullptr));
                        break;
                    case cf::ELEMENT_WATER:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", nullptr));
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", nullptr));
                        break;
                    case cf::ELEMENT_ICE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", nullptr));
                        break;
                    case cf::ELEMENT_WIND:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", nullptr));
                        break;
                    case cf::ELEMENT_EARTH:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", nullptr));
                        break;
                    }
                    if (rec2.value[0] == '0') {
                        sprintf(buf, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
                    } else {
                        if (rec2.valueType != CItemBoxGemRec::VALUE_NONE) {
                            if (rec2.valueType >= CItemBoxGemRec::VALUE_PERCENT &&
                                rec2.valueType <= CItemBoxGemRec::VALUE_PERCENT_2) {
                                text.format("%s%s", rec2.value, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                            } else {
                                text.format("%s ", rec2.value);
                            }
                        } else {
                            text.format("%s ", rec2.value);
                        }
                        sprintf(buf, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), nullptr);
                    }
                    u16 skillId = rec->getImpl()->getSkillId(rec);
                    char* skillName = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
                    text.format("%s%s", skillName, rec2.rankName);
                    itemVal = rec->getImpl()->getSkillId(rec);
                    itemCount = (rec)->getRank();
                    value = (s16)rec->getImpl()->getSkillValue(rec);
                } else {
                    CItemRec* sub = record->getImpl()->getSlotGem(record, (u8)i);
                    if (sub != nullptr && sub->mSlot.mEnabled != 0) {
                        char* label;
                        itemVal = sub->mSlot.mId;
                        BdatHeader* skillBdat = ::cf::CfBdat::spBtlSkillListFileData;
                        label = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (sub->mWord.mRank - 1));
                        u8 st = BdatGetU8Direct(skillBdat, "atr_type", itemVal);
                        switch (st) {
                        case cf::ELEMENT_NONE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", nullptr));
                            break;
                        case cf::ELEMENT_FIRE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", nullptr));
                            break;
                        case cf::ELEMENT_WATER:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", nullptr));
                            break;
                        case cf::ELEMENT_ELECTRIC:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", nullptr));
                            break;
                        case cf::ELEMENT_ICE:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", nullptr));
                            break;
                        case cf::ELEMENT_WIND:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", nullptr));
                            break;
                        case cf::ELEMENT_EARTH:
                            tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", nullptr));
                            break;
                        }
                        if ((s16)sub->mWord.mValue == 0) {
                            sprintf(buf, "txt_ethvalue%02d", idx);
                            LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
                        } else {
                            u8 valueType = BdatGetU8Direct(skillBdat, "rvs_type", itemVal);
                            if (valueType != 0) {
                                if (valueType >= 3 && valueType <= 4) {
                                    text.format("%d%s", (s16)sub->mWord.mValue, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                                } else {
                                    text.format("%d ", (s16)sub->mWord.mValue);
                                }
                            } else {
                                text.format("%d ", (s16)sub->mWord.mValue);
                            }
                            sprintf(buf, "txt_ethvalue%02d", idx);
                            LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), nullptr);
                        }
                        char* s = BdatGetStrDirect(skillBdat, "name", itemVal);
                        text.format("%s%s", s, label);
                        itemCount = (u8)sub->mWord.mRank;
                        value = (s16)sub->mWord.mValue;
                    } else {
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", nullptr));
                        text.format("%s", BdatGetStrByTableKey("MNU_item", "name", 0x2a));
                    }
                }
                sprintf(buf, "txt_eth%02d", idx);
                LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), nullptr);
                if (tex != nullptr) PaneSetTexPalette(pane, tex);
                if (mKind != KIND_EQUIP) {
                    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
                    mPage.SetItemId((u8)i, itemVal);
                    mPage.SetKind((u8)i, ITEM_KIND_GEM);
                    mPage.SetRank((u8)i, itemCount);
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
                TPLPalette* tex = nullptr;
                text.format("jwl_skill%d", idx);
                u16 nameId = BdatGetU16Direct(obj, text.c_str(), cat);
                if (nameId != 0) {
                    CItemBoxGemRec rec3 = BuildGemRec(nameId, nullptr);
                    switch (rec3.element) {
                    case cf::ELEMENT_NONE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", nullptr));
                        break;
                    case cf::ELEMENT_FIRE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys01.tpl", nullptr));
                        break;
                    case cf::ELEMENT_WATER:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys02.tpl", nullptr));
                        break;
                    case cf::ELEMENT_ELECTRIC:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys03.tpl", nullptr));
                        break;
                    case cf::ELEMENT_ICE:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys04.tpl", nullptr));
                        break;
                    case cf::ELEMENT_WIND:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys05.tpl", nullptr));
                        break;
                    case cf::ELEMENT_EARTH:
                        tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys06.tpl", nullptr));
                        break;
                    }
                    if (rec3.value[0] == '0') {
                        sprintf(buf2, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf2, "", nullptr);
                    } else {
                        if (rec3.valueType != CItemBoxGemRec::VALUE_NONE) {
                            if (rec3.valueType >= CItemBoxGemRec::VALUE_PERCENT &&
                                rec3.valueType <= CItemBoxGemRec::VALUE_PERCENT_2) {
                                text.format("%s%s", rec3.value, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                            } else {
                                text.format("%s ", rec3.value);
                            }
                        } else {
                            text.format("%s ", rec3.value);
                        }
                        sprintf(buf2, "txt_ethvalue%02d", idx);
                        LayoutSetTextBoxFmtValue(mpLayout, buf2, text.c_str(), nullptr);
                    }
                    char* s = BuildItemNameStr(nameId);
                    text.format("%s%s", s, rec3.rankName);
                    itemVal = BdatGetItemId(nameId);
                    itemCount = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", nameId);
                    val = (u8)BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", nameId);
                } else {
                    tex = static_cast<TPLPalette*>(mTexArcResAcc->GetResource(tag, "mf00_reg30_crys00.tpl", nullptr));
                    text.format("%s", BdatGetStrByTableKey("MNU_item", "name", 0x2a));
                }
                sprintf(buf2, "txt_eth%02d", idx);
                LayoutSetTextBoxFmtValue(mpLayout, buf2, text.c_str(), nullptr);
                if (tex != nullptr) PaneSetTexPalette(pane, tex);
                if (mKind != KIND_EQUIP) {
                    nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
                    nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
                    mPage.SetItemId((u8)i, (s16)itemVal);
                    mPage.SetKind((u8)i, ITEM_KIND_GEM);
                    mPage.SetRank((u8)i, (u8)itemCount);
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

// Whether an arts book still teaches something, and the member it is for.
void CItemBoxInfo::ShowArtsBook(u16 itemId) {
    ClearArtsBook();
    ClearArmour();
    CItemBoxArtsBookRec local = BuildArtsBookRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (local.learned) row = 0x2b;
    char* label = BdatGetStrByTableKey(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, nullptr);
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
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
    }
}
// Values of a gem. All members can use it.
void CItemBoxInfo::ShowGem(u16 itemId, CItemData* data, u32 equipTarget) {
    ClearGem();
    ClearArmour();
    CItemBoxGemRec rec = BuildGemRec(itemId, data);

    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", rec.rankName, nullptr);
    ml::FixStr<32> caption;
    if ((s8)rec.value[0] == 0x30) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", nullptr);
    } else {
        if (rec.valueType != CItemBoxGemRec::VALUE_NONE) {
            if (rec.valueType >= CItemBoxGemRec::VALUE_PERCENT &&
                rec.valueType <= CItemBoxGemRec::VALUE_PERCENT_2) {
                caption.format("%s%s", rec.value, BdatGetStrByTableKey("MNU_item", "name", 0x21));
            } else {
                caption.format("%s ", rec.value);
            }
        } else {
            caption.format("%s ", rec.value);
        }
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", caption.mString, nullptr);
    }

    CItemData* item = data != nullptr ? data : nullptr;
    const char* txt;
    if (data != nullptr) {
        txt = item->getImpl()->getName(item);
    } else {
        txt = BuildItemNameStr(itemId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", txt, nullptr);

    if (mKind != KIND_EQUIP) {
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName("txt_para51", true);
        nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2, mpLayout->GetRootPane());
        u16 id;
        if (data != nullptr) {
            id = item->getImpl()->getSkillId(item);
        } else {
            id = BdatGetItemId(itemId);
        }
        mPage.SetItemId(0, id);
        mPage.SetKind(0, (data != nullptr) ? ITEM_KIND_GEM : ITEM_KIND_CRYSTAL);
        mPage.SetRank(0, (data != nullptr)
            ? item->getRank()
            : 0);
        mPage.SetValue(0, (data != nullptr)
            ? item->getImpl()->getSkillValue(item)
            : 0);
        mPage.SetPos(0, pos);
    }

    u16 cat;
    if (data != nullptr) {
        cat = item->getImpl()->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u8 st = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)cat);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52",
                             BdatGetStrByTableKey("MNU_item", "name", (u8)st + 0x15), nullptr);

    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        caption.format("pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, caption.mString, -1);
        GXColorS10 colors[2] = { mHighlightBlack, mHighlightWhite };
        caption.format("pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(caption.mString, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (data == nullptr) continue;
        int slot = getPartyPcId(i);
        if (slot == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
        // Equipment kinds and the member's equipped ids, weapon first.
        u8 kinds[6] = { 2, 4, 5, 6, 7, 8 };
        s16 ids[6] = { member->equip.items[5], member->equip.items[0], member->equip.items[1],
                       member->equip.items[2], member->equip.items[3], member->equip.items[4] };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* cand = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (cand == nullptr || cand->mBits == 0) continue;
            u8 cnt = cand->getImpl()->getSlotNum(cand);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int itemVal =
                    cand->getImpl()->getSlotGemId(cand, (u8)k);
                CItemData* hit = CItemBlock::getKindItem(ITEM_KIND_GEM, itemVal);
                if (hit == nullptr || hit->mBits == 0 || data != hit) continue;
                caption.format("pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (slot == getPartyPcId((equipTarget >> 8) & 0xFF)) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                }
                if (tex == nullptr) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
                if (tex != nullptr) {
                    PaneSetTexPaletteByName(mpLayout, caption.mString, tex);
                }
            }
        }
    }
}

// Type and area of a collectable.
void CItemBoxInfo::ShowCollectable(u16 itemId) {
    ClearCollectable();
    ClearArmour();
    CItemBoxCollectRec rec = BuildCollectRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", rec.typeName, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", rec.mapName, nullptr);
}

// Rank and skills of a crystal.
void CItemBoxInfo::ShowCrystal(u16 itemId, CItemData* data) {
    u8 slotState = 9;
    ClearCrystal();
    ClearArmour();
    CItemBoxCrystalRec1 cur = BuildCrystalRec(itemId, data);
    ml::FixStr<32> text(false);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value30", cur.rankName, nullptr);
    for (u8 i = 0; i < cur.count; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf, cur.names[i], nullptr);
        if (mKind != KIND_EQUIP) {
            nw4r::lyt::Pane* pane =
                mpLayout->GetRootPane()->FindPaneByName(buf, true);
            nw4r::lyt::Pane* pane2 =
                mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(pane, pane2,
                          mpLayout->GetRootPane());
            mPage.SetItemId(i, cur.skillIds[i]);
            mPage.SetKind(i, slotState);
            mPage.SetPos(i, pos);
        }
        text.clear();
        sprintf(buf, "txt_value%02d", i + 0x1f);
        text.format("%d%s", cur.values[i],
                    BdatGetStrByTableKey("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mpLayout, buf, text.c_str(), nullptr);
    }
}
void CItemBoxInfo::ClearWeapon() {
    u32 idx;
    s16 zero = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 blackColor;
        blackColor.b = zero;
        blackColor.a = mHighlightBlack.a;
        blackColor.g = zero;
        blackColor.r = zero;
        GXColorS10 whiteColor;
        whiteColor.b = zero;
        whiteColor.a = mHighlightWhite.a;
        whiteColor.g = zero;
        whiteColor.r = zero;
        GXColorS10 args[2] = {blackColor, whiteColor};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}
void CItemBoxInfo::ClearArmour() {
    u32 idx;
    s16 shade = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para24", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 colorA;
        colorA.b = shade;
        colorA.a = mHighlightBlack.a;
        colorA.g = shade;
        colorA.r = shade;
        GXColorS10 colorB;
        colorB.b = shade;
        colorB.a = mHighlightWhite.a;
        colorB.g = shade;
        colorB.r = shade;
        GXColorS10 args[2] = {colorA, colorB};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}

void CItemBoxInfo::ClearGemSlots() {
    u32 index;
    for (u32 i = 0; i < 3; i++) {
        index = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_ethcol%02d", index);
        nw4r::lyt::Pane* r = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        r->SetVisible(false);
        sprintf(buf, "txt_ethvalue%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        sprintf(buf, "txt_eth%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
    }
}
void CItemBoxInfo::ClearArtsBook() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", "", nullptr);
    u32 idx;
    for (u32 i = 0; (u8)i < getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        // Selection colours: only the alpha of each highlight colour is kept.
        s16 zero = 0;
        GXColorS10 blackColor;
        blackColor.b = zero;
        blackColor.a = mHighlightBlack.a;
        blackColor.g = zero;
        blackColor.r = zero;
        GXColorS10 whiteColor;
        whiteColor.b = zero;
        whiteColor.a = mHighlightWhite.a;
        whiteColor.g = zero;
        whiteColor.r = zero;
        GXColorS10 args[2] = {blackColor, whiteColor};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, args[(u8)j]);
            }
        }
    }
}

void CItemBoxInfo::ClearGem() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value50",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value51",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para52",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para51",
                  "", nullptr);
}

void CItemBoxInfo::ClearCollectable() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value60",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value61",
                  "", nullptr);
}

void CItemBoxInfo::ClearCrystal() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value30",
                  "", nullptr);
    for (u32 i = 0; i < 4; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (u8)i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", nullptr);
        sprintf(buf, "txt_value%02d", (u8)i + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", nullptr);
    }
}

// Shows the faces of the party, all dark.
void CItemBoxInfo::ShowMembers() {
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
            TPLPalette* found = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(tag, tplName, nullptr));
            if (found != nullptr) {
                idx = (u32)((u8)i + 1);
                char buf[0x20];
                sprintf(buf, "pic_pc%02d", idx);
                nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                PaneSetTexPalette(pane2, found);
                PaneSetVtxColorAll(pane2, 0x777777ffu);
                s16 zero = 0;
                GXColorS10 blackColor;
                blackColor.b = zero;
                blackColor.a = mHighlightBlack.a;
                blackColor.g = zero;
                blackColor.r = zero;
                GXColorS10 whiteColor;
                whiteColor.b = zero;
                whiteColor.a = mHighlightWhite.a;
                whiteColor.g = zero;
                whiteColor.r = zero;
                GXColorS10 args[2] = {blackColor, whiteColor};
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

// The repeated blocks below stay written out: this file is built for size, where an
// inline function of this length with more than one use becomes a call, and retail has none.

// Tints a stat row by the sign of the change: red for worse, green for better.
#define ITEMBOX_DELTA_COLOR(valuePane, labelPane, delta)                \
    do {                                                                \
        GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;              \
        GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;        \
        GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;              \
        GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;        \
        if ((delta) < 0) {                                              \
            labelBlack = itemBoxInfo_labelDownBlack;                        \
            labelWhite = itemBoxInfo_labelDownWhite;                  \
            valueBlack = itemBoxInfo_valueDownBlack;                        \
            valueWhite = itemBoxInfo_valueDownWhite;                  \
        } else if ((delta) > 0) {                                       \
            labelBlack = itemBoxInfo_labelUpBlack;                          \
            labelWhite = itemBoxInfo_labelUpWhite;                    \
            valueBlack = itemBoxInfo_valueUpBlack;                          \
            valueWhite = itemBoxInfo_valueUpWhite;                    \
        }                                                               \
        PaneSetTevColors((valuePane), &valueBlack, &valueWhite);      \
        PaneSetTevColors((labelPane), &labelBlack, &labelWhite);      \
    } while (0)

// HP row tint: three value panes share one label pane.
#define ITEMBOX_DELTA_COLOR3(valuePane, valuePane2, valuePane3, labelPane, delta) \
    do {                                                                \
        GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;              \
        GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;        \
        GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;              \
        GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;        \
        if ((delta) < 0) {                                              \
            labelBlack = itemBoxInfo_labelDownBlack;                        \
            labelWhite = itemBoxInfo_labelDownWhite;                  \
            valueBlack = itemBoxInfo_valueDownBlack;                        \
            valueWhite = itemBoxInfo_valueDownWhite;                  \
        } else if ((delta) > 0) {                                       \
            labelBlack = itemBoxInfo_labelUpBlack;                          \
            labelWhite = itemBoxInfo_labelUpWhite;                    \
            valueBlack = itemBoxInfo_valueUpBlack;                          \
            valueWhite = itemBoxInfo_valueUpWhite;                    \
        }                                                               \
        PaneSetTevColors((valuePane), &valueBlack, &valueWhite);      \
        PaneSetTevColors((valuePane2), &valueBlack, &valueWhite);     \
        PaneSetTevColors((valuePane3), &valueBlack, &valueWhite);     \
        PaneSetTevColors((labelPane), &labelBlack, &labelWhite);      \
    } while (0)

// Ready once the layout and the icons are loaded.
void CItemBoxInfo::OnFileLoaded() {
    if (mpLayout == nullptr || mTexArcResAcc == nullptr) {
        return;
    }
    mReady = 1;
    mActive = 1;
}

void CItemBoxInfo::ShowMemberStats(u16 equipTarget, CItemData* newItem, u32 canEquip) {
    u8 memberRaw = (u8)((equipTarget >> 8) & 0xFF);
    u8 type = (u8)((equipTarget >> 4) & 0xF);
    u8 slot = (u8)(equipTarget & 0xF);
    if (slot == 0) {
        CItemData* selectedItem = newItem != nullptr ? newItem : nullptr;
        if (selectedItem != nullptr) {
            type = (u8)(selectedItem)->mWord.mKind;
        }
    }

    cf::CtrlObjectParamPartyIds partyData = cf::CtrlObjectParamWork::getSlots()->ids;
    for (u32 row = 0; row < 2; row++) {
        for (u8 col = 0; col < 3; col++) {
            u8 id = (u8)partyData.battle[col];
            if (id != 0) {
                cf::CfObjectActor* actor = findPcByDataId(id);
                if (actor != nullptr) {
                    actor->updateStats(nullptr);
                }
            }
        }
    }

    // ---- character setup ----
    u8 memberId = getPartyPcId(memberRaw);
    int member = memberId;
    cf::CtrlObjectParamEntry* charObj = cf::CtrlObjectParamWork::getCharEntry(memberId);
    if (findPcByDataId(member) == nullptr) {
        charObj->updateParam(1);
    }
    cf::CActorParam* stats = &charObj->mParam;

    s32 hp = (s32)stats->getHp();
    s32 maxHp = (s32)stats->getMaxHp();
    if (hp > 9999) hp = 9999;
    if (maxHp > 9999) maxHp = 9999;

    LayoutSetTextBoxFmtValue(mpLayout, "txt_para736",
        BdatGetStrDirect(::cf::CfBdat::spBtlPcListFileData, "name", member), nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value700", stats->getLevel());
    setLayoutTextBoxNumber(mpLayout, "txt_value702", stats->getTotalExp());
    LayoutSetTextBoxInt(mHpValue, hp);
    LayoutSetTextBoxInt(mMaxHpValue, maxHp);
    SetLayoutSelfText(mHpSeparator, BdatGetStrByTableKey("MNU_item", "name", 0x82), nullptr);

    // ---- stat sub-objects ----
    cf::CActorStats* totalStats = stats->getTotalStats();
    cf::CActorStats* tableStats = stats->getTableStats();
    cf::CActorStatRates* rateBonus = stats->getRateBonusSum();
    charObj->equip.getStats(5);

    // ---- arts sum ----
    s32 weightSum = (s32)SumArmorWeight(member, 0);
    u32 weightReduction = GetSkillBonus(member, 0x97);
    if (weightReduction != 0) {
        weightSum = weightSum - (s32)weightReduction;
        if (weightSum < 0) weightSum = 0;
    }

    // ---- stat bars (display formula) ----
    s16 ether = (0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)(totalStats->eth + GetGemEffect(member, 0x21, nullptr))));
    s16 strength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, 0x1, nullptr))));
    s16 etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, nullptr))));
    s16 agility = (0.01f * ((100.0f + (f32)rateBonus->agi) * (f32)(totalStats->agi + GetGemEffect(member, 0x41, nullptr) - weightSum)));
    s16 defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, nullptr))));
    s16 critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member, 0x54, nullptr))));
    s16 hpStat = (totalStats->maxHp + (f32)RoundHalfAway0(
        0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + GetGemEffect(member, 0x11, nullptr)))));
    if (hpStat > 9999) hpStat = 9999;

    // With skill 0x30 the bars are worked out again.
    if (HasNoGem(member, nullptr)) {
        s32 equipBonus = GetSkillBonus(member, 0x30);
        if (equipBonus != 0) {
            ether = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)equipBonus) * (f32)(totalStats->eth + GetGemEffect(member, 0x21, nullptr))));
            strength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)equipBonus) * (f32)(totalStats->str + GetGemEffect(member, 0x1, nullptr))));
            agility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)equipBonus) *
                (f32)(totalStats->agi + GetGemEffect(member, 0x41, nullptr) - weightSum)));
            hpStat = (totalStats->maxHp + (f32)RoundHalfAway0(
                0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + (equipBonus + GetGemEffect(member, 0x11, nullptr))))));
            if (hpStat > 9999) hpStat = 9999;
        }
    }

    // ---- current weapon block ----
    CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
    if (weapon != nullptr && weapon->mBits != 0) {
        CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
        s32 attackLow = strength + CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr);
        s32 attackHigh = strength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
        if (attackLow > attackHigh) attackLow = attackHigh;
        char* rangeSeparator = BdatGetStrByTableKey("MNU_item", "name", 0xB);
        ml::FixStr<32> str;
        str.format("%d%s%d", attackLow, rangeSeparator, attackHigh);
        SetLayoutSelfText(mAttackValue, str.c_str(), nullptr);
    }

    // ---- numbers ----
    if (agility <= 0) agility = 1;
    LayoutSetTextBoxInt(mStrengthValue, strength);
    LayoutSetTextBoxInt(mAgilityValue, agility);
    LayoutSetTextBoxInt(mEtherValue, ether);
    LayoutSetTextBoxInt(mDefenseValue, defense);
    LayoutSetTextBoxInt(mEtherDefenseValue, etherDefense);
    LayoutSetTextBoxInt(mMaxHpValue, hpStat);
    ml::FixStr<32> textBuffer;
    char* percentSuffix = BdatGetStrByTableKey(
        "MNU_item", "name", 0x80);
    textBuffer.format("%d%s", critRate, percentSuffix);
    SetLayoutSelfText(mCritRateValue, textBuffer.mString, nullptr);
    textBuffer.format("%d%s", (s16)(totalStats->guardRate), percentSuffix);
    SetLayoutSelfText(mGuardRateValue, textBuffer.mString, nullptr);

    // ---- 20x color application ----
    GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
    GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
    GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
    GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
    PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
    PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
    PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
    PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);

    // ---- stat panel (newItem != NULL, canEquip != 0) ----
    if (newItem != nullptr && canEquip != 0) {
        if (slot == 0) {
        s32 oldEquipBonus = 0;
        s32 newEquipBonus = 0;
        if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, 0x30);
        if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, 0x30);

        // row A: 0x21 -> panes 0x60/0x64
        s16 strengthDelta = 0;
        {
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, nullptr))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) *
                (f32)(totalStats->eth + GetGemEffect(member, 0x21, newItem))));
            s16 etherDelta = (s16)(newEther - oldEther);
            LayoutSetTextBoxInt(mEtherValue, newEther);
            ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);
        }

        // row B: 0x1 -> panes 0x50/0x54
        {
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, nullptr))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, newItem))));
            strengthDelta = (s16)(newStrength - oldStrength);
            LayoutSetTextBoxInt(mStrengthValue, newStrength);
            ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);
        }

        s16 agilityBase = totalStats->agi;
        s32 weightSum = (s32)SumArmorWeight(member, 0);
        u32 weightReduction = GetSkillBonus(member, 0x97);
        if (weightReduction != 0) {
            weightSum -= (s32)weightReduction;
            if (weightSum < 0) weightSum = 0;
        }

        // row C: 0x41 -> panes 0x58/0x5C
        {
            agilityBase -= (s16)weightSum;
            if (agilityBase <= 0) agilityBase = 1;
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)(agilityBase + GetGemEffect(member, 0x41, nullptr))));
            s16 newAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)newEquipBonus) *
                (f32)(agilityBase + GetGemEffect(member, 0x41, newItem))));
            s16 agilityDelta = (s16)(newAgility - oldAgility);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }

        // row D: 0x11 + RoundHalfAway0 -> panes 0x40/0x48
        {
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, 0x11, nullptr))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, 0x11, newItem))))));
            if (oldMaxHp > 9999) oldMaxHp = 9999;
            if (newMaxHp > 9999) newMaxHp = 9999;
            s16 maxHpDelta = (s16)(newMaxHp - oldMaxHp);
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
            GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
            GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
            GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
            if (maxHpDelta < 0) {
                labelBlack = itemBoxInfo_labelDownBlack;
                labelWhite = itemBoxInfo_labelDownWhite;
                valueBlack = itemBoxInfo_valueDownBlack;
                valueWhite = itemBoxInfo_valueDownWhite;
            } else if (maxHpDelta > 0) {
                labelBlack = itemBoxInfo_labelUpBlack;
                labelWhite = itemBoxInfo_labelUpWhite;
                valueBlack = itemBoxInfo_valueUpBlack;
                valueWhite = itemBoxInfo_valueUpWhite;
            }
            PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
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
            CItemBoxWeaponRec oldWeapon = BuildWeaponRec(GetFilledItemId(item));
            CItemBoxWeaponRec newWeapon = BuildWeaponRec(newItem->mWord.mId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, 0x30);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, nullptr))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, newItem))));
            // oldAttackLow is not used, but retail works it out.
            s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)oldWeapon.damageLow, nullptr);
            s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)oldWeapon.damageHigh, nullptr);
            s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)newWeapon.damageLow, newItem);
            s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)newWeapon.damageHigh, newItem);
            if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
            s32 attackDelta = newAttackHigh - oldAttackHigh;
            newWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldWeapon.etherDefense) + newWeapon.etherDefense + GetGemEffect(member, 0x31, newItem))));
            oldWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member,
                0x31, nullptr))));
            newWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldWeapon.defense) + newWeapon.defense + GetGemEffect(member, 0x51, newItem))));
            oldWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, nullptr))));
            newWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                (f32)((totalStats->critRate - oldWeapon.critRate) + newWeapon.critRate + GetGemEffect(member, 0x54, newItem))));
            oldWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member,
                0x54, nullptr))));
            s16 defenseDelta = (s16)(newWeapon.defense - oldWeapon.defense);
            s16 etherDefenseDelta = (s16)(newWeapon.etherDefense - oldWeapon.etherDefense);
            s16 critRateDelta = (s16)(newWeapon.critRate - oldWeapon.critRate);
            s16 guardRateDelta = (s16)(newWeapon.guardRate - oldWeapon.guardRate);
            textBuffer.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
            SetLayoutSelfText(mAttackValue, textBuffer.mString, nullptr);
            LayoutSetTextBoxInt(mDefenseValue, newWeapon.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newWeapon.etherDefense);
            textBuffer.format("%d%s", newWeapon.critRate, BdatGetStrByTableKey("MNU_item", "name", 0x80));
            SetLayoutSelfText(mCritRateValue, textBuffer.mString, nullptr);
            textBuffer.format("%d%s", (s32)totalStats->guardRate + (s32)guardRateDelta, BdatGetStrByTableKey("MNU_item", "name", 0x80));
            SetLayoutSelfText(mGuardRateValue, textBuffer.mString, nullptr);
            // delta colors (5 rows)
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
            ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);
            ITEMBOX_DELTA_COLOR(mGuardRateValue, mGuardRateLabel, guardRateDelta);
        } else {
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(newItem->mWord.mId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, newItem->mWord.mId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, 0x30);
            // arm-type scaling of the entry value pairs
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            {
                    switch (oldArmorType) {
                        case ARM_TYPE_HEAVY: {
                            s32 effect_3 = GetSkillBonus(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_3);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_3);
                            }
                            s32 effect_24 = GetSkillBonus(member, 0x24);
                            if (effect_24 != 0) {
                                oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)effect_24);
                            }
                            break;
                        }
                        case ARM_TYPE_MEDIUM: {
                            s32 effect_2 = GetSkillBonus(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_2);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_2);
                            }
                            break;
                        }
                        case ARM_TYPE_LIGHT: {
                            s32 effect_1 = GetSkillBonus(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_1);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_1);
                            }
                            break;
                        }
                    }
                }
            u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
            {
                    switch (newArmorType) {
                        case ARM_TYPE_HEAVY: {
                            s32 effect_3 = GetSkillBonus(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_3);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_3);
                            }
                            s32 effect_24 = GetSkillBonus(member, 0x24);
                            if (effect_24 != 0) {
                                newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)effect_24);
                            }
                            break;
                        }
                        case ARM_TYPE_MEDIUM: {
                            s32 effect_2 = GetSkillBonus(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_2);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_2);
                            }
                            break;
                        }
                        case ARM_TYPE_LIGHT: {
                            s32 effect_1 = GetSkillBonus(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_1);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_1);
                            }
                            break;
                        }
                    }
                }
            // weight
            s32 weightReduction = GetSkillBonus(member, 0x97);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] +
                charObj->equip.items[3] + charObj->equip.items[4]);
            if (slotSum <= -5) {
                GetSkillBonus(member, 0x1A);
            }
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, 0x31, newItem))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, nullptr))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, 0x51, newItem))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, nullptr))));
            s16 defenseDelta;
            s16 etherDefenseDelta;
            s16 critRateDelta = 0;
            s16 agilityDelta;
            // embedded weapon block
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (weapon != nullptr && weapon->mBits != 0) {
                BuildWeaponRec(weapon->mWord.mId);
                s16 newCritRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                    (f32)(totalStats->critRate + GetGemEffect(member, 0x54, newItem))));
                s16 oldCritRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                    (f32)(totalStats->critRate + GetGemEffect(member, 0x54, nullptr))));
                critRateDelta = (s16)(newCritRate - oldCritRate);
                char* percentSuffix = BdatGetStrByTableKey(
                    "MNU_item", "name", 0x80);
                textBuffer.format("%d%s", newCritRate,
                                   percentSuffix);
                SetLayoutSelfText(mCritRateValue,
                              textBuffer.mString, nullptr);
            }

            defenseDelta = (s16)(newArmor.defense - oldArmor.defense);
            etherDefenseDelta = (s16)(newArmor.etherDefense - oldArmor.etherDefense);

            s16 oldAgility = (0.01f *
                ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                 (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, 0x41, nullptr))));
            s16 newAgility = (0.01f *
                ((100.0f + (f32)newEquipBonus) *
                 (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member, 0x41, newItem))));
            if (oldAgility <= 0) oldAgility = 1;
            if (newAgility <= 0) newAgility = 1;
            agilityDelta = (s16)(newAgility - oldAgility);
            s32 attackDelta = 0;
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, nullptr))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, newItem))));
                s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr); // not used
                s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
                s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, newItem);
                s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, newItem);
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                attackDelta = newAttackHigh - oldAttackHigh;
                textBuffer.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
                SetLayoutSelfText(mAttackValue, textBuffer.mString, nullptr);
            }
            // numbers
            LayoutSetTextBoxInt(mDefenseValue, newArmor.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newArmor.etherDefense);
            LayoutSetTextBoxInt(mAgilityValue, (s16)newAgility);
            // delta colors (4 rows)
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
            ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }
        } else {
        // The values with the item that is shown in place of the worn one.
        {
        s32 currentEquipBonus = 0;
        if (HasNoGem(member, nullptr)) {
            currentEquipBonus = GetSkillBonus(member, 0x30);
        }
        s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)currentEquipBonus) *
            (f32)((totalStats->eth) + (GetGemEffect(member, 0x21, nullptr)))));
        s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)((totalStats->eth) + (SumGemBonus(member, 0x21, newItem, slot)))));
        s16 etherDelta = (s16)(newEther - oldEther);
        LayoutSetTextBoxInt(mEtherValue, newEther);
        ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);

        s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)currentEquipBonus) *
            (f32)((totalStats->str) + (GetGemEffect(member, 0x01, nullptr)))));
        s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)((totalStats->str) + (SumGemBonus(member, 0x01, newItem,
            slot)))));
        s16 strengthDelta = (s16)(newStrength - oldStrength);
        LayoutSetTextBoxInt(mStrengthValue, newStrength);
        ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);

        s16 oldHp = (totalStats->maxHp + (f32)RoundHalfAway0(
            0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + (currentEquipBonus +
                GetGemEffect(member, 0x11, nullptr))))));
        s16 newHp = (totalStats->maxHp + (f32)RoundHalfAway0(
            0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp +
                SumGemBonus(member, 0x11, newItem, slot)))));
        if (oldHp > 9999) oldHp = 9999;
        if (newHp > 9999) newHp = 9999;
        s16 hpDelta = (s16)(newHp - oldHp);
        if (stats->getHp() > (f32)newHp) {
            LayoutSetTextBoxInt(mHpValue, newHp);
        }
        LayoutSetTextBoxInt(mMaxHpValue, newHp);
        {
            ITEMBOX_DELTA_COLOR3(mHpValue, mMaxHpValue, mHpSeparator, mHpLabel, hpDelta);
        }

        s16 oldEtherDefense = (0.01f * ((100.0f + (f32)(rateBonus->armEth)) * (f32)((totalStats->armEth) + (GetGemEffect(member, 0x31,
            nullptr)))));
        s16 newEtherDefense = (0.01f * ((100.0f + (f32)(rateBonus->armEth)) *
            (f32)((totalStats->armEth) + (SumGemBonus(member, 0x31, newItem, slot)))));
        s16 etherDefenseDelta = (s16)(newEtherDefense - oldEtherDefense);
        LayoutSetTextBoxInt(mEtherDefenseValue, newEtherDefense);
        ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);

        s16 agilityBase = totalStats->agi;
        s32 weightSum = (s32)SumArmorWeight(member, 0);
        s32 weightReduction = (s32)GetSkillBonus(member, 0x97);
        if (weightReduction != 0) {
            weightSum -= weightReduction;
            if (weightSum < 0) weightSum = 0;
        }
        agilityBase -= (s16)weightSum;
        if (agilityBase <= 0) agilityBase = 1;
        s16 oldAgility = (0.01f *
            ((100.0f + (f32)rateBonus->agi + (f32)currentEquipBonus) *
             (f32)(agilityBase + GetGemEffect(member, 0x41, nullptr))));

        s16 newAgility = (0.01f * ((100.0f + (f32)(rateBonus->agi)) * (f32)((agilityBase) + (SumGemBonus(member, 0x41, newItem, slot)))));
        s16 agilityDelta = (s16)(newAgility - oldAgility);
        LayoutSetTextBoxInt(mAgilityValue, newAgility);
        ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);

        s16 oldDefense = (0.01f * ((100.0f + (f32)(rateBonus->armPhy)) * (f32)((totalStats->armPhy) + (GetGemEffect(member, 0x51, nullptr)))));
        s16 newDefense = (0.01f * ((100.0f + (f32)(rateBonus->armPhy)) * (f32)((totalStats->armPhy) + (SumGemBonus(member, 0x51,
            newItem, slot)))));
        s16 defenseDelta = (s16)(newDefense - oldDefense);
        LayoutSetTextBoxInt(mDefenseValue, newDefense);
        ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);

        s16 oldCritRate = (0.01f * ((100.0f + (f32)(rateBonus->critRate)) * (f32)((totalStats->critRate) + (GetGemEffect(member, 0x54,
            nullptr)))));
        s16 newCritRate = (0.01f * ((100.0f + (f32)(rateBonus->critRate)) *
            (f32)((totalStats->critRate) + (SumGemBonus(member, 0x54, newItem, slot)))));
        s16 critRateDelta = (s16)(newCritRate - oldCritRate);
        textBuffer.format("%d%s", newCritRate, BdatGetStrByTableKey("MNU_item", "name", 0x80));
        SetLayoutSelfText(mCritRateValue, textBuffer.mString, nullptr);
        ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);

        s32 attackDelta = 0;
        CItemData* currentWeaponItem = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
        if (currentWeaponItem != nullptr && currentWeaponItem->mBits != 0) {
            CItemBoxWeaponRec weaponStats = BuildWeaponRec(currentWeaponItem->mWord.mId);
            s16 oldAttackBase = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)currentEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x01, nullptr))));
            s16 newAttackBase = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + SumGemBonus(member, 0x01,
                newItem, slot))));

            // The result is not used: the comparison starts from the upper bound.
            CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr);
            u16 oldAttackHigh = oldAttackBase + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
            u16 newAttackLow = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.damageLow *
                (SumGemBonus(member, 0x52, newItem, slot) + GetSkillBonus(member, 0x2D) + 100)));
            u16 newAttackHigh = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.damageHigh *
                (SumGemBonus(member, 0x53, newItem, slot) + GetSkillBonus(member, 0x2D) + 100)));
            if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
            attackDelta = newAttackHigh - oldAttackHigh;

            textBuffer.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
            SetLayoutSelfText(mAttackValue,
                          textBuffer.mString, nullptr);
        }
        ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
        }
        }

    } else if (newItem != nullptr && canEquip == 0) {
        // ---- equip-detail / simple path (canEquip == 0) ----
        if (slot == 0 && type != ITEM_KIND_WEAPON && CanWearArmour(member, newItem)) {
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
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(newItem->mWord.mId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, newItem->mWord.mId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, 0x30);
            // The three values without the new item (oldEther, oldStrength, oldMaxHp) are not used, but retail works them out.
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, nullptr))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) *
                (f32)(totalStats->eth + GetGemEffect(member, 0x21, newItem))));
            LayoutSetTextBoxInt(mEtherValue, (s16)newEther);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, nullptr))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, newItem))));
            LayoutSetTextBoxInt(mStrengthValue, (s16)newStrength);
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, 0x11, nullptr))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, 0x11, newItem))))));
            if (newMaxHp > 9999) newMaxHp = 9999;
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            // arm-type scaling of entry value pairs
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            {
                    switch (oldArmorType) {
                        case ARM_TYPE_HEAVY: {
                            s32 effect_3 = GetSkillBonus(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_3);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_3);
                            }
                            s32 effect_24 = GetSkillBonus(member, 0x24);
                            if (effect_24 != 0) {
                                oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)effect_24);
                            }
                            break;
                        }
                        case ARM_TYPE_MEDIUM: {
                            s32 effect_2 = GetSkillBonus(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_2);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_2);
                            }
                            break;
                        }
                        case ARM_TYPE_LIGHT: {
                            s32 effect_1 = GetSkillBonus(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale_1);
                                oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale_1);
                            }
                            break;
                        }
                    }
                }
            u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
            {
                    switch (newArmorType) {
                        case ARM_TYPE_HEAVY: {
                            s32 effect_3 = GetSkillBonus(member, 0x0D);
                            if (effect_3 != 0) {
                                f32 scale_3 = 100.0f + (f32)effect_3; scale_3 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_3);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_3);
                            }
                            s32 effect_24 = GetSkillBonus(member, 0x24);
                            if (effect_24 != 0) {
                                newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)effect_24);
                            }
                            break;
                        }
                        case ARM_TYPE_MEDIUM: {
                            s32 effect_2 = GetSkillBonus(member, 0x0C);
                            if (effect_2 != 0) {
                                f32 scale_2 = 100.0f + (f32)effect_2; scale_2 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_2);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_2);
                            }
                            break;
                        }
                        case ARM_TYPE_LIGHT: {
                            s32 effect_1 = GetSkillBonus(member, 0x0B);
                            if (effect_1 != 0) {
                                f32 scale_1 = 100.0f + (f32)effect_1; scale_1 *= 0.01f;
                                newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale_1);
                                newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale_1);
                            }
                            break;
                        }
                    }
                }
            // weight
            s32 weightReduction = GetSkillBonus(member, 0x97);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] +
                charObj->equip.items[3] + charObj->equip.items[4]);
            if (slotSum <= -5) {
                GetSkillBonus(member, 0x1A);
            }
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, 0x31, newItem))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, nullptr))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, 0x51, newItem))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, nullptr))));
            // oldAgility is not used, but retail works it out.
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, 0x41, nullptr))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                0x41, newItem))));
            if (newAgility <= 0) newAgility = 1;
            // embedded weapon block
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, 0x1, nullptr))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, 0x1, newItem))));
                s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr); // not used
                s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
                s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr);
                s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                textBuffer.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
                SetLayoutSelfText(mAttackValue, textBuffer.mString, nullptr);
            }
            // numbers
            LayoutSetTextBoxInt(mDefenseValue, newArmor.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newArmor.etherDefense);
            LayoutSetTextBoxInt(mAgilityValue, (s16)newAgility);
            // 20x color application (selected palette A8/B0/C8/D0)
            GXColorS10 labelBlack = itemBoxInfo_slotValueBlack;
            GXColorS10 labelWhite = itemBoxInfo_slotValueWhite;
            GXColorS10 valueBlack = itemBoxInfo_nameValueBlack;
            GXColorS10 valueWhite = itemBoxInfo_nameValueWhite;
            PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);

        } else {
        // ---- simple path ----
        GXColorS10 labelBlack = itemBoxInfo_slotValueBlack;
        GXColorS10 labelWhite = itemBoxInfo_slotValueWhite;
        GXColorS10 valueBlack = itemBoxInfo_nameValueBlack;
        GXColorS10 valueWhite = itemBoxInfo_nameValueWhite;
        SetLayoutSelfText(mHpValue, "", nullptr);
        SetLayoutSelfText(mMaxHpValue, "", nullptr);
        SetLayoutSelfText(mHpSeparator, "", nullptr);
        PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mStrengthValue, "", nullptr);
        PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mAgilityValue, "", nullptr);
        PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mEtherValue, "", nullptr);
        PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mAttackValue, "", nullptr);
        PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mDefenseValue, "", nullptr);
        PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mEtherDefenseValue, "", nullptr);
        PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mCritRateValue, "", nullptr);
        PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mGuardRateValue, "", nullptr);
        PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);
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
        if (itemW != nullptr) {
            CItemImpl* itemImpl = itemW->getImpl();
            u8 cnt = itemImpl->getSlotNum(itemW);
            for (u8 i = 0; i < 3; i++) {
                CItemBoxInfoEntry slotEntry;
                if (i < cnt) {
                    CItemImpl* recordImpl = itemW->getImpl();
                    CItemRec* e = recordImpl->getSlotGem(itemW, i);
                    if (e != nullptr) {
                        slotEntry = CItemBoxInfoEntry(e->mSlot.mId,
                                                (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                listA[listIdxA++] = slotEntry;
                if (type != ITEM_KIND_WEAPON || newItem == nullptr) {
                    listB[listIdxB++] = slotEntry;
                }
            }
        }
        // The new item for the weapon is a gem for one of its slots, or another weapon.
        if (type == ITEM_KIND_WEAPON && newItem != nullptr) {
            CItemData* candidateWeapon = newItem != nullptr ? newItem : nullptr;
            if (candidateWeapon != nullptr && candidateWeapon->mBits != 0) {
            bool isGem = (candidateWeapon)->mWord.mKind == ITEM_KIND_GEM;
            if (isGem) {
                if (canEquip != 0) {
                    for (u8 i = 0; i < 3; i++) {
                        CItemBoxInfoEntry slotEntry;
                        if (i == slot - 1) {
                            slotEntry = CItemBoxInfoEntry(
                                (candidateWeapon)->getSkillId(),
                                (candidateWeapon)->getSkillValue(),
                                (candidateWeapon)->getRank());
                        }
                        listB[listIdxB++] = slotEntry;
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
                    CItemBoxInfoEntry slotEntry;
                    if (i < count) {
                        CItemImpl* recordImpl = candidateWeapon->getImpl();
                        CItemRec* record = recordImpl->getSlotGem(candidateWeapon, i);
                        if (record != nullptr) {
                            slotEntry = CItemBoxInfoEntry(record->mSlot.mId,
                                                    (s16)record->mWord.mValue, record->mWord.mRank);
                        }
                    }
                    listB[listIdxB++] = slotEntry;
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
                CItemBoxInfoEntry slotEntry;
                CItemData* item = items[i];
                if (item != nullptr) {
                    CItemImpl* itemImpl = item->getImpl();
                    u8 cnt = itemImpl->getSlotNum(item);
                    if (cnt != 0) {
                        CItemImpl* recordImpl = item->getImpl();
                        CItemRec* e = recordImpl->getSlotGem(item, 0);
                        if (e != nullptr) {
                            slotEntry = CItemBoxInfoEntry(e->mSlot.mId,
                                                    (s16)e->mWord.mValue, e->mWord.mRank);
                        }
                    }
                }
                listA[listIdxA++] = slotEntry;
                if (type != slotTypes[i] || newItem == nullptr) {
                    listB[listIdxB++] = slotEntry;
                }
                if (type == slotTypes[i] && newItem != nullptr) {
                    CItemBoxInfoEntry added;
                    CItemData* cand = newItem != nullptr ? newItem : nullptr;
                    if (cand != nullptr && cand->mBits != 0) {
                        if ((cand)->mWord.mKind == ITEM_KIND_GEM) {
                            added = CItemBoxInfoEntry(
                                (cand)->getSkillId(),
                                (cand)->getSkillValue(),
                                (cand)->getRank());
                        } else if (canEquip != 0 || newItem != nullptr) {
                            CItemImpl* countImpl = cand->getImpl();
                            u8 count = countImpl->getSlotNum(cand);
                            if (count != 0) {
                                CItemImpl* recordImpl = cand->getImpl();
                                CItemRec* record = recordImpl->getSlotGem(cand, 0);
                                if (record != nullptr) {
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

        // A gem takes the place of the one in the selected slot.
        if (type == ITEM_KIND_GEM) {
            CItemBoxInfoEntry candidate;
            CItemData* replacement = newItem != nullptr ? newItem : nullptr;
            if (replacement != nullptr && canEquip != 0) {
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
                    if (equipped != nullptr && equipped->mBits != 0) {
                        CItemImpl* countImpl = equipped->getImpl();
                        u16 count = (u16)countImpl->getSlotNum(equipped);
                        for (u8 itemIndex = 0; itemIndex < count; itemIndex++) {
                            CItemImpl* indexImpl = equipped->getImpl();
                            s16 crystalId = (s16)indexImpl->getSlotGemId(equipped, itemIndex);
                            if (crystalId != -1) {
                                CItemData* crystal = CItemBlock::getKindItem(ITEM_KIND_GEM, crystalId);
                                if (crystal != nullptr && crystal->mBits != 0 &&
                                    crystal == replacement) {
                                    if (equipmentIndex == 0) {
                                        destination = itemIndex + 1;
                                    } else {
                                        destination = equipmentIndex + 3;
                                    }
                                    break;
                                }
                            } else if (replacement == nullptr) {
                                CItemImpl* recordImpl = equipped->getImpl();
                                CItemRec* record = recordImpl->getSlotGem(equipped, itemIndex);
                                if (record == nullptr || record->mSlot.mEnabled == 0) continue;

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
        u16 oldIds[8] = {0};
        s32 oldValues[8] = {0};
        u8 oldRanks[8] = {0};
        u16 newIds[8] = {0};
        s32 newValues[8] = {0};
        u8 newRanks[8] = {0};
        u8 oldCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listA[i].skillId;
            u32 val = listA[i].value;
            u8 flag = listA[i].rank;
            if (id == 0) {
                oldIds[oldCount] = id;
                oldValues[oldCount] = val;
                oldRanks[oldCount] = flag;
                oldCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < oldCount; j++) {
                        if (id == oldIds[j]) {
                            oldValues[j] += val;
                            for (u8 k = j + 1; k < oldCount; k++) {
                                if (id == oldIds[k]) oldValues[k] = oldValues[j];
                            }
                            found = 1;
                            oldIds[oldCount] = id;
                            oldValues[oldCount] = oldValues[j];
                            oldRanks[oldCount] = flag;
                            oldCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    oldIds[oldCount] = id;
                    oldValues[oldCount] = val;
                    oldRanks[oldCount] = flag;
                    oldCount++;
                }
            }
        }
        // same for listB
        u8 newCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listB[i].skillId;
            u32 val = listB[i].value;
            u8 flag = listB[i].rank;
            if (id == 0) {
                newIds[newCount] = id;
                newValues[newCount] = val;
                newRanks[newCount] = flag;
                newCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < newCount; j++) {
                        if (id == newIds[j]) {
                            newValues[j] += val;
                            for (u8 k = j + 1; k < newCount; k++) {
                                if (id == newIds[k]) newValues[k] = newValues[j];
                            }
                            found = 1;
                            newIds[newCount] = id;
                            newValues[newCount] = newValues[j];
                            newRanks[newCount] = flag;
                            newCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    newIds[newCount] = id;
                    newValues[newCount] = val;
                    newRanks[newCount] = flag;
                    newCount++;
                }
            }
        }
        for (u8 i = 0; i < 8; i++) {
            if (oldIds[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", oldIds[i]);
                if (oldValues[i] > cap) oldValues[i] = cap;
            }
            if (newIds[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", newIds[i]);
                if (newValues[i] > cap) newValues[i] = cap;
            }
        }

        // better/worse flags comparing listB vs listA
        u8 cmp[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = newIds[i];
            s32 compareValue = newValues[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = oldValues[j];
                    if (compareId == oldIds[j]) {
                        if (compareValue > listValue) cmp[i] = 1;
                        else if (compareValue < listValue) cmp[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) cmp[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = oldValues[i];
                if (compareId == oldIds[i]) {
                    if (compareValue > listValue) cmp[i] = 1;
                    else if (compareValue < listValue) cmp[i] = 2;
                    done = 1;
                }
                if (!done) cmp[i] = 1;
            }
        }
        // clear duplicate ids in listB
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = newIds[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == newIds[j]) newIds[j] = 0;
                }
            }
        }

        // pane name setup
        nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::lyt::Pane* layoutRoot = mpLayout->GetRootPane();
        char labelName[0x20];
        char valueName[0x20];
        for (u8 i = 0; i < 8; i++) {
            sprintf(labelName, "txt_para7%02d", i * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", i + 0x10);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
        }

        u8 row = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = newIds[i];
            s32 val = newValues[i];
            u8 flag = newRanks[i];
            u8 change = cmp[i];
            if (id == 0) continue;
            sprintf(labelName, "txt_para7%02d", row * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName(labelName, true);
            nw4r::math::VEC3 quad = ScalePaneWorldPos(labelPane, root, layoutRoot);
            // The rows go into two columns of four by turns.
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            mPage.SetItemId((u8)idx, id);
            mPage.SetKind((u8)idx, ITEM_KIND_GEM);
            mPage.SetRank((u8)idx, flag);
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)val;
            }
            mPage.SetPos((u8)idx, quad);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), nullptr);
            if (val == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
            } else {
                u8 rvs = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (rvs != 0) {
                    if (rvs == 3 || rvs == 4) {
                        textBuffer.format("%d%s", (s32)val, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                    } else {
                        textBuffer.format("%d ", (s32)val);
                    }
                } else {
                    textBuffer.format("%d ", (s32)val);
                }
                LayoutSetTextBoxFmtValue(mpLayout, valueName, textBuffer.mString, nullptr);
                if (newItem != nullptr && canEquip == 0 &&
                    (slot != 0 || type == ITEM_KIND_WEAPON || !CanWearArmour(member, newItem))) {
                    LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
                }
            }
            GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
            GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
            GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
            GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
            s32 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", id);
            if (val >= cap) {
                labelBlack = itemBoxInfo_labelSpecialBlack;
                labelWhite = itemBoxInfo_labelSpecialWhite;
                valueBlack = itemBoxInfo_valueSpecialBlack;
                valueWhite = itemBoxInfo_valueSpecialWhite;
            } else if (change == 1) {
                labelBlack = itemBoxInfo_labelUpBlack;
                labelWhite = itemBoxInfo_labelUpWhite;
                valueBlack = itemBoxInfo_valueUpBlack;
                valueWhite = itemBoxInfo_valueUpWhite;
            } else if (change == 2) {
                labelBlack = itemBoxInfo_labelDownBlack;
                labelWhite = itemBoxInfo_labelDownWhite;
                valueBlack = itemBoxInfo_valueDownBlack;
                valueWhite = itemBoxInfo_valueDownWhite;
            }
            if (newItem != nullptr && canEquip == 0) {
                labelBlack = itemBoxInfo_slotValueBlack;
                labelWhite = itemBoxInfo_slotValueWhite;
                valueBlack = itemBoxInfo_nameValueBlack;
                valueWhite = itemBoxInfo_nameValueWhite;
            }
            PaneSetTevColorsByName(mpLayout, labelName, &labelBlack, &labelWhite);
            PaneSetTevColorsByName(mpLayout, valueName, &valueBlack, &valueWhite);
            row++;
        }
    }
}

CItemBoxInfoEntry::CItemBoxInfoEntry(u16 id, u32 v, u8 skillRank) {
    skillId = id;
    value = v;
    rank = skillRank;
}

s32 CItemBoxInfo::CalcDamageLow(u16 member, s32 damage, CItemData* data) {
    u32 statusBonus = GetSkillBonus(member, 0x2d);
    u32 effectBonus = GetGemEffect(member, 0x52, data);
    return 0.01f * (damage * (s32)(effectBonus + statusBonus + 0x64));
}

s32 CItemBoxInfo::CalcDamageHigh(u16 member, s32 damage, CItemData* data) {
    u32 statusBonus = GetSkillBonus(member, 0x2d);
    u32 effectBonus = GetGemEffect(member, 0x53, data);
    return 0.01f * (damage * (s32)(effectBonus + statusBonus + 0x64));
}
// Sum of one effect over the member's equipment, with the candidate in place of the item
// it would replace. Limited by the skill's cap.
s32 CItemBoxInfo::GetGemEffect(u16 member, u32 category, CItemData* data) {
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
            if (data != nullptr &&
                (s32)bytes[(u8)slot] == (s32)(data)->mWord.mKind)
                item = data;
            if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != nullptr && r->mBits != 0) {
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
                        if (sub != nullptr) {
                            if (category == sub->mSlot.mId) {
                                result += (s16)sub->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (data != nullptr) {
                CItemData* itemB = nullptr;
                if ((s32)bytes[(u8)slot] ==
                    (s32)(data)->mWord.mKind)
                    itemB = data;
                if (itemB != nullptr && itemB->mBits != 0) {
                    CItemImpl* instB = itemB->getImpl();
                    u8 countB = instB->getSlotNum(itemB);
                    for (u8 j = 0; j < countB; j++) {
                        CItemImpl* inst2B = itemB->getImpl();
                        s16 v = inst2B->getSlotGemId(itemB, j);
                        if (v != -1) {
                            CItemData* rB = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                            if (rB != nullptr && rB->mBits != 0) {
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
                            if (subB != nullptr) {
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

// `slot` is a GemSlot. An equipped
// candidate counts as absent, so it is not added twice.
s32 CItemBoxInfo::SumGemBonus(u16 member, u32 category, CItemData* candidate, s32 slot) {
    (void)this;
    u32 type = 0;
    u32 index = 0;
    switch (slot) {
        case GEM_SLOT_WEAPON_1:
        case GEM_SLOT_WEAPON_2:
        case GEM_SLOT_WEAPON_3:
            index = (u8)(slot - 1);
            type = ITEM_KIND_WEAPON;
            break;
        case GEM_SLOT_HEAD: type = ITEM_KIND_HEAD; index = 0; break;
        case GEM_SLOT_BODY: type = ITEM_KIND_BODY; index = 0; break;
        case GEM_SLOT_ARM: type = ITEM_KIND_ARM; index = 0; break;
        case GEM_SLOT_WAIST: type = ITEM_KIND_WAIST; index = 0; break;
        case GEM_SLOT_LEGG: type = ITEM_KIND_LEGG; index = 0; break;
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
        if (item == nullptr || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            CItemImpl* inst2 = item->getImpl();
            s16 v = inst2->getSlotGemId(item, (u8)j);
            if (v == -1) continue;
            CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
            if (r == nullptr || r->mBits == 0) continue;
            if (r == candidate) {
                candidate = nullptr;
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
        if (item == nullptr || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            if (candidate != nullptr && slotB == type && (u8)j == index) {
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
                    if (r != nullptr && r->mBits != 0) {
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
                    if (sub != nullptr && category == (u32)sub->mSlot.mId) {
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
s32 CItemBoxInfo::GetSkillBonus(u16 member, u32 skillId) {
    cf::CActorParamStatusTable* obj;
    s32 result = 0;
    obj = &cf::CtrlObjectParamWork::getCharEntry(member)->mStatusTable;
    if (obj->TestBit(skillId) != 0) {
        result = obj->SumValues(skillId);
    }
    return result;
}

// Only for armour: reads the table of the armour, also when the item is a weapon.
u32 CItemBoxInfo::CanWearArmour(u32 member, CItemData* data) {
    if (member == 0 || data == nullptr) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u8 result = BdatGetU8Direct(g, buf, BdatGetItemId(data->mWord.mId));
    return result != 0;
}
// What the armour takes off the agility, with the new item in place of the one of its kind.
u32 CItemBoxInfo::SumArmorWeight(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u16 newType = itemId ? BdatGetItemType(itemId) : 0;
    u16 newId = itemId ? BdatGetItemId(itemId) : 0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = 4; i <= 8; i++) {
        u8 ii = (u8)i;
        if (ii == newType) continue;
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
        if (r == nullptr) continue;
        if (r->mBits == 0) continue;
        result += BdatGetU8Direct(g, "eva_rate", BdatGetItemId(r->mWord.mId));
    }
    if (itemId != 0) {
        result += BdatGetU8Direct(g, "eva_rate", newId);
    }
    return result;
}
// Whether the member's equipment, with the new item put on, holds no gem at all.
u32 CItemBoxInfo::HasNoGem(u16 member, CItemData* data) {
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
            if (data != nullptr && slot == (s32)data->mWord.mKind) item = data;
            if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != nullptr && r->mBits != 0) return 0;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* sub = inst3->getSlotGem(item, j);
                        if (sub != nullptr && sub->mSlot.mId != 0) return 0;
                    }
                }
            }
        } else {
            if (data != nullptr) {
                CItemData* item = nullptr;
                if (bytes[i] == (s32)data->mWord.mKind) item = data;
                if (item != nullptr && item->mBits != 0) {
                    CItemImpl* inst = item->getImpl();
                    u8 count = inst->getSlotNum(item);
                    for (u8 j = 0; j < count; j++) {
                        CItemImpl* inst2 = item->getImpl();
                        s16 v = inst2->getSlotGemId(item, j);
                        if (v != -1) {
                            CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                            if (r != nullptr && r->mBits != 0) return 0;
                        } else {
                            CItemImpl* inst3 = item->getImpl();
                            CItemRec* sub = inst3->getSlotGem(item, j);
                            if (sub != nullptr && sub->mSlot.mId != 0) return 0;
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
    if (mArcFile == fh) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x14000,
                                      "CItemBoxInfo", 1);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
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

        if (mKind != KIND_SELL && mKind != KIND_BUY) {
            mpLayout->GetRootPane()->FindPaneByName("nul_shop", true)->SetVisible(false);
        }
        if (mKind != KIND_EXCHANGE) {
            mpLayout->GetRootPane()->FindPaneByName("nul_excange", true)->SetVisible(false);
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01",
                      BdatGetStrByTableKey("MNU_item", "name", 0xa), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04",
                      BdatGetStrByTableKey("MNU_item", "name", 0xd), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08",
                      BdatGetStrByTableKey("MNU_item", "name", 0x11), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10",
                      BdatGetStrByTableKey("MNU_item", "name", 0x12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11",
                      BdatGetStrByTableKey("MNU_item", "name", 0xc), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22",
                      BdatGetStrByTableKey("MNU_item", "name", 0x13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para30",
                      BdatGetStrByTableKey("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50",
                      BdatGetStrByTableKey("MNU_item", "name", 0x18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60",
                      BdatGetStrByTableKey("MNU_item", "name", 0x24), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61",
                      BdatGetStrByTableKey("MNU_item", "name", 0x25), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para700",
                      BdatGetStrByTableKey("MNU_item", "name", 0x70), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para702",
                      BdatGetStrByTableKey("MNU_item", "name", 0x72), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para703",
                      BdatGetStrByTableKey("MNU_item", "name", 0x73), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para705",
                      BdatGetStrByTableKey("MNU_item", "name", 0x74), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para706",
                      BdatGetStrByTableKey("MNU_item", "name", 0x79), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para708",
                      BdatGetStrByTableKey("MNU_item", "name", 0x75), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para709",
                      BdatGetStrByTableKey("MNU_item", "name", 0x7b), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para710",
                      BdatGetStrByTableKey("MNU_item", "name", 0x76), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para713",
                      BdatGetStrByTableKey("MNU_item", "name", 0x77), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para716",
                      BdatGetStrByTableKey("MNU_item", "name", 0x78), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para717",
                      BdatGetStrByTableKey("MNU_item", "name", 0x7e), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23",
                      BdatGetStrByTableKey("MNU_item", "name", 0x2f), nullptr);

        if (mKind == KIND_SELL || mKind == KIND_BUY) {
            char* label = BdatGetStrByTableKey("MNU_item", "name", 3);
            ml::FixStr<32> caption;
            caption.format("%d%s", CItemBlock::getMoney(), label);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                          caption.c_str(), nullptr);
        } else if (mKind == KIND_EXCHANGE) {
            u8 kind = (u8)getNpcRace(mNpcId);
            char* s;
            if (kind == 0) {
                s = BdatGetStrByTableKey("MNU_relate", "name", 0x24);
            } else {
                s = BdatGetStrByTableKey("MNU_relate", "name", kind + 0x1F);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npctype", s, nullptr);
            char* name = BdatGetStrDirect(
                ::cf::CfBdat::spFldNpcListFileData, "name", mNpcId);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcname",
                          GetBdatNameByNumId(name), nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcframe",
                          BdatGetStrByTableKey("MNU_item", "name", 0x2d), nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange00",
                          "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange01",
                          "", nullptr);
        }

        // Take the colours of the layout as they are; the renderers swap them per row.
        nw4r::lyt::Pane* highlightPane = mpLayout->GetRootPane()->FindPaneByName("pic_pcbs01", true);
        GXColorS10 highlightBlack = PaneGetTevColor(highlightPane, 0);
        mHighlightBlack = highlightBlack;
        GXColorS10 highlightWhite = PaneGetTevColor(highlightPane, 1);
        mHighlightWhite = highlightWhite;

        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName("txt_para700", true);
        GXColorS10 labelBlack = PaneGetTevColor(labelPane, 0);
        itemBoxInfo_labelNeutralBlack = labelBlack;
        GXColorS10 labelWhite = PaneGetTevColor(labelPane, 1);
        itemBoxInfo_labelNeutralWhite = labelWhite;
        {
            s16 blackAlpha = itemBoxInfo_labelNeutralBlack.a;
            s16 whiteAlpha = itemBoxInfo_labelNeutralWhite.a;
            itemBoxInfo_labelUpBlack.a = blackAlpha;
            itemBoxInfo_labelUpWhite.a = whiteAlpha;
            itemBoxInfo_labelDownBlack.a = blackAlpha;
            itemBoxInfo_labelDownWhite.a = whiteAlpha;
            itemBoxInfo_labelSpecialBlack.a = blackAlpha;
            itemBoxInfo_labelSpecialWhite.a = whiteAlpha;
        }

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value700", true);
        GXColorS10 valueBlack = PaneGetTevColor(valuePane, 0);
        itemBoxInfo_valueNeutralBlack = valueBlack;
        GXColorS10 valueWhite = PaneGetTevColor(valuePane, 1);
        itemBoxInfo_valueNeutralWhite = valueWhite;
        {
            s16 blackAlpha = itemBoxInfo_valueNeutralBlack.a;
            s16 whiteAlpha = itemBoxInfo_valueNeutralWhite.a;
            itemBoxInfo_valueUpBlack.a = blackAlpha;
            itemBoxInfo_valueUpWhite.a = whiteAlpha;
            itemBoxInfo_valueDownBlack.a = blackAlpha;
            itemBoxInfo_valueDownWhite.a = whiteAlpha;
            itemBoxInfo_valueSpecialBlack.a = blackAlpha;
            itemBoxInfo_valueSpecialWhite.a = whiteAlpha;
        }

        nw4r::lyt::Pane* slotPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 slotBlack = PaneGetTevColor(slotPane, 0);
        itemBoxInfo_slotLabelBlack = slotBlack;
        GXColorS10 slotWhite = PaneGetTevColor(slotPane, 1);
        itemBoxInfo_slotLabelWhite = slotWhite;
        itemBoxInfo_slotValueBlack.a = itemBoxInfo_slotLabelBlack.a;
        itemBoxInfo_slotValueWhite.a = itemBoxInfo_slotLabelWhite.a;

        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 nameBlack = PaneGetTevColor(namePane, 0);
        itemBoxInfo_nameLabelBlack = nameBlack;
        GXColorS10 nameWhite = PaneGetTevColor(namePane, 1);
        itemBoxInfo_nameLabelWhite = nameWhite;
        itemBoxInfo_nameValueBlack.a = itemBoxInfo_nameLabelBlack.a;
        itemBoxInfo_nameValueWhite.a = itemBoxInfo_nameLabelWhite.a;

        ShowMembers();

        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd00",
                      BdatGetStrByTableKey("MNU_item", "name", 6), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd02",
                      BdatGetStrByTableKey("MNU_item", "name", 9), nullptr);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd01", (u8)0);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd03", (u8)0);
        mpLayout->GetRootPane()->FindPaneByName("nul_scnd", true)->SetVisible(false);

        nw4r::lyt::Pane* cacheRoot = mpLayout->GetRootPane();
        mHpValue = cacheRoot->FindPaneByName("txt_value703", true);
        mHpLabel = cacheRoot->FindPaneByName("txt_para703", true);
        mMaxHpValue = cacheRoot->FindPaneByName("txt_value704", true);
        mHpSeparator = cacheRoot->FindPaneByName("txt_para704", true);
        mStrengthValue = cacheRoot->FindPaneByName("txt_value705", true);
        mStrengthLabel = cacheRoot->FindPaneByName("txt_para705", true);
        mAgilityValue = cacheRoot->FindPaneByName("txt_value708", true);
        mAgilityLabel = cacheRoot->FindPaneByName("txt_para708", true);
        mEtherValue = cacheRoot->FindPaneByName("txt_value710", true);
        mEtherLabel = cacheRoot->FindPaneByName("txt_para710", true);
        mAttackValue = cacheRoot->FindPaneByName("txt_value706", true);
        mAttackLabel = cacheRoot->FindPaneByName("txt_para706", true);
        mDefenseValue = cacheRoot->FindPaneByName("txt_value712", true);
        mDefenseLabel = cacheRoot->FindPaneByName("txt_para713", true);
        mEtherDefenseValue = cacheRoot->FindPaneByName("txt_value714", true);
        mEtherDefenseLabel = cacheRoot->FindPaneByName("txt_para716", true);
        mCritRateValue = cacheRoot->FindPaneByName("txt_value709", true);
        mCritRateLabel = cacheRoot->FindPaneByName("txt_para709", true);
        mGuardRateValue = cacheRoot->FindPaneByName("txt_value715", true);
        mGuardRateLabel = cacheRoot->FindPaneByName("txt_para717", true);

        OnFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == fh) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CItemBoxInfoTex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        u8* texData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 = CLibLayout::createArcResourceAccessor();
        mTexArcResAcc = acc2;
        acc2->Attach(texData, "arc");
        OnFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    return false;
}

CItemBoxInfo2::CItemBoxInfo2(u8 kind, u16 mode)
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAcc(nullptr), mTexArcResAcc(nullptr), mpLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mHpValue(nullptr), mHpLabel(nullptr), mMaxHpValue(nullptr), mHpSeparator(nullptr), mStrengthValue(nullptr),
      mStrengthLabel(nullptr), mAgilityValue(nullptr), mAgilityLabel(nullptr), mEtherValue(nullptr), mEtherLabel(nullptr),
      mAttackValue(nullptr), mAttackLabel(nullptr), mDefenseValue(nullptr), mDefenseLabel(nullptr), mEtherDefenseValue(nullptr),
      mEtherDefenseLabel(nullptr), mCritRateValue(nullptr), mCritRateLabel(nullptr), mGuardRateValue(nullptr), mGuardRateLabel(nullptr),
      mActive(0), mState(0), mReady(0), mIdle(1),
      mKind(kind), mNpcId(mode) {
    mPage.Reset();
}

CItemBoxInfo2::~CItemBoxInfo2() {}

void CItemBoxInfo2::LoadFiles() {
    mtl::ALLOC_HANDLE handle = mtl::MemManager::getHandleMEM2();
    mArcFile = CDeviceFile::readFile(handle, "menu/jp/ItemBoxInfo.arc", this, 0, 0);
    handle = mtl::MemManager::getHandleMEM2();
    mIconFile = CDeviceFile::readFile(handle, "menu/jp/tpl/CrystalIcon.arc", this, 0, 0);
}

void CItemBoxInfo2::UpdateAnims() {
    if (mActive != 0) {
        switch (mState) {
            case CItemBoxInfo::STATE_OPENING: StepOpening(); break;
            case CItemBoxInfo::STATE_OPENING_INFO: StepOpeningInfo(); break;
            case CItemBoxInfo::STATE_CLOSING_INFO: StepClosingInfo(); break;
            case CItemBoxInfo::STATE_CLOSING: StepClosing(); break;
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
    closeFileHandle(&mArcFile);
    closeFileHandle(&mIconFile);
    mActive = 0;
    if (mpLayout != nullptr) {
        delete mpLayout;
        mpLayout = nullptr;
    }
    mAnimIn = nullptr;
    mAnimInfoIn = nullptr;
    releaseArcResourceAccessor(mArcResAcc);
    releaseArcResourceAccessor(mTexArcResAcc);
    mMemRegion.deleteRegion();
    mIconMemRegion.deleteRegion();
}

u32 CItemBoxInfo2::IsReady() {
    return mReady;
}

void CItemBoxInfo2::Open() {
    if (mState != CItemBoxInfo::STATE_CLOSED) return;
    mState = CItemBoxInfo::STATE_OPENING;
    mIdle = 0;
    ShowMembers();
}

void CItemBoxInfo2::Close() {
    if (mState == CItemBoxInfo::STATE_OPEN) {
        mState = CItemBoxInfo::STATE_CLOSING_INFO;
        mIdle = 0;
    }
}

void CItemBoxInfo2::SetItem(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip) {
    mPage.Clear();
    ShowMemberStats(itemId, data, partyIndex, canEquip);
    CItemData* item = data != nullptr ? data : nullptr;
    u16 id = item != nullptr ? item->mWord.mId : 0;
    if (mKind == CItemBoxInfo::KIND_EQUIP) itemId = id;
    int kind = (u8)BdatGetItemType(itemId);
    if (item != nullptr && (item->isDropCrystal() || item->isMadeCrystal())) kind = ITEM_KIND_CRYSTAL;
    switch (kind) {
    case ITEM_KIND_WEAPON:
        ShowWeapon(itemId, data, partyIndex);
        break;
    case ITEM_KIND_GEM:
        ShowGem(itemId, data, partyIndex);
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        ShowArmour(itemId, data, partyIndex);
        break;
    case ITEM_KIND_CRYSTAL:
        ShowCrystal(itemId, data);
        break;
    case ITEM_KIND_COLLECT:
        ShowCollectable(itemId);
        break;
    case ITEM_KIND_ARTS:
        ShowArtsBook(itemId);
        break;
    default:
        ClearWeapon();
        ClearArmour();
        ClearGemSlots();
        ClearArtsBook();
        ClearGem();
        ClearCollectable();
        ClearCrystal();
        break;
    }
    char* s = BdatGetStrByTableKey("MNU_item", "name", 3);
    ml::FixStr<32> caption;
    caption.format("%d%s", CItemBlock::getMoney(), s);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00", caption.c_str(), nullptr);
}
void CItemBoxInfo2::SetNamedText(int index, char* text) {
    char buf[0x20];
    sprintf(buf, "txt_excange%02d", index);
    LayoutSetTextBoxFmtValue(mpLayout, buf, text, nullptr);
}

nw4r::math::VEC3 CItemBoxInfo2::GetSlotPos(u8 index) {
    char buf[0x20];
    sprintf(buf, "pic_pcbs%02d", index + 1);
    nw4r::lyt::Pane* root = mpLayout->GetRootPane();
    nw4r::math::VEC3 pos = ScalePaneWorldPos(root->FindPaneByName(buf, true),
                      root->FindPaneByName("nul_proportion", true), root);
    return pos;
}
void CItemBoxInfo2::StepOpening() {
    if (advanceAnimTransform(mAnimIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimIn, false);
        mpLayout->SetAnimationEnable(mAnimInfoIn, true);
        mState = CItemBoxInfo::STATE_OPENING_INFO;
    }
}

void CItemBoxInfo2::StepOpeningInfo() {
    if (advanceAnimTransform(mAnimInfoIn, 1.0f) != 0) {
        mState = CItemBoxInfo::STATE_OPEN;
        mIdle = 1;
    }
}

void CItemBoxInfo2::StepClosingInfo() {
    if (AnimRewindFrame(mAnimInfoIn, 1.0f) != 0) {
        mpLayout->SetAnimationEnable(mAnimInfoIn, false);
        mpLayout->SetAnimationEnable(mAnimIn, true);
        mState = CItemBoxInfo::STATE_CLOSING;
    }
}
void CItemBoxInfo2::StepClosing() {
    if (AnimRewindFrame(mAnimIn, 1.0f) != 0) {
        mIdle = 1;
        mState = CItemBoxInfo::STATE_CLOSED;
    }
}

CItemBoxWeaponRec CItemBoxInfo2::BuildWeaponRec(u16 itemId) {
    CItemBoxWeaponRec rec;
    if (itemId == 0) {
        memset(&rec, 0, 0x34);
        return rec;
    }
    {
        BdatHeader* global = ::cf::CfBdat::spItmWpnListFileData;
        BdatGetItemType(itemId);
        u16 id = BdatGetItemId(itemId);
        rec.damageLow = BdatGetU16Direct(global, "dmg_low", id);
        rec.damageHigh = BdatGetU16Direct(global, "dmg_hi", id);
        rec.defense = BdatGetU8Direct(global, "arm_phy", id);
        rec.etherDefense = BdatGetU8Direct(global, "arm_eth", id);
        rec.critRate = BdatGetU8Direct(global, "att_lev", id);
        rec.interval = BdatGetU8Direct(global, "speed", id) / 10.0f;
        rec.guardRate = BdatGetU8Direct(global, "grd_rate", id);
        if (BdatGetU8Direct(global, "flag", id) & 4) {
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
            u16 r = lookup->getTableLevel();
            rec.damageLow = 1.4f * (f32)(rec.damageLow * r);
            u32 artsWord2 = lookup->getTableLevel();
            rec.damageHigh = (s16)(1.5f * (f32)(rec.damageHigh * (u16)artsWord2));
            if (rec.damageLow >= 999) rec.damageLow = 999;
            if (rec.damageHigh >= 999) rec.damageHigh = 999;
        }
        for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
            u8 slot = getPartyPcId(i);
            char buf[0x20];
            sprintf(buf, "equip_pc%d", (u8)slot);
            rec.flags[0][(u8)i] = BdatGetU8Direct(global, buf, id) != 0;
            if ((u8)slot == 0xb && id == 0x4c) rec.flags[0][(u8)i] = 1;
            if (rec.flags[0][(u8)i] == 0) continue;
            rec.interval += getAttackInterval((u8)slot);
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)slot);
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[5]);
            if (item == nullptr || item->mBits == 0) continue;
            u32 cat = BdatGetItemId(item->mWord.mId);
            u16 oldDamageLow = BdatGetU16Direct(global, "dmg_low", cat);
            u16 oldDamageHigh = BdatGetU16Direct(global, "dmg_hi", cat);
            f32 ratio = (f32)(BdatGetU8Direct(global, "speed", cat) / 10.0f);
            f32 slotRatio = calcDamageRate((u32)oldDamageLow, (u32)oldDamageHigh, 0, ratio);
            u8 armPhy = BdatGetU8Direct(global, "arm_phy", cat);
            u8 armEth = BdatGetU8Direct(global, "arm_eth", cat);
            if (rec.damageRate > slotRatio) rec.flags[1][(u8)i] = 1;
            else if (rec.damageRate < slotRatio) rec.flags[1][(u8)i] = 2;
            else rec.flags[1][(u8)i] = 0;
            if (rec.defense > armPhy) rec.flags[2][(u8)i] = 1;
            else if (rec.defense < armPhy) rec.flags[2][(u8)i] = 2;
            else rec.flags[2][(u8)i] = 0;
            if (rec.etherDefense > armEth) rec.flags[3][(u8)i] = 1;
            else if (rec.etherDefense < armEth) rec.flags[3][(u8)i] = 2;
            else rec.flags[3][(u8)i] = 0;
        }
        rec.damageRate = calcDamageRate((u16)rec.damageLow, (u16)rec.damageHigh, 0, rec.interval);
    }
    return rec;
}
// As CItemBoxInfo::BuildArmourRec, but a member without the needed armour skill still gets
// the comparison.
CItemBoxArmourRec CItemBoxInfo2::BuildArmourRec(u16 item) {
    CItemBoxArmourRec rec;
    if (item == 0) {
        memset(&rec, 0, 0x1C);
        return rec;
    }
    BdatHeader* global = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.defense = BdatGetU8Direct(global, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(global, "arm_eth", id);
    rec.weight = BdatGetU8Direct(global, "eva_rate", id);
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
        if (equipped == nullptr || equipped->mBits == 0) continue;
        u32 cat = BdatGetItemId(equipped->mWord.mId);
        u8 oldDefense = BdatGetU8Direct(global, "arm_phy", cat);
        u8 oldEtherDefense = BdatGetU8Direct(global, "arm_eth", cat);
        if (rec.defense > oldDefense) rec.defenseChange[(u8)i] = 1;
        else if (rec.defense < oldDefense) rec.defenseChange[(u8)i] = 2;
        else rec.defenseChange[(u8)i] = 0;
        if (rec.etherDefense > oldEtherDefense) rec.etherDefenseChange[(u8)i] = 1;
        else if (rec.etherDefense < oldEtherDefense) rec.etherDefenseChange[(u8)i] = 2;
        else rec.etherDefenseChange[(u8)i] = 0;
    }
    return rec;
}
CItemBoxGemRec CItemBoxInfo2::BuildGemRec(u16 itemId, CItemData* data) {
    u16 cat;
    u32 wide;
    CItemData* item = data != nullptr ? data : nullptr;
    BdatHeader* skillList = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == nullptr) {
        BdatGetItemType(itemId);
    }
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        cat = inst->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u32 count;
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        count = (u16)inst->getRank(item);
    } else {
        count = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxGemRec rec;
    rec.rank = (u8)count;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)count - 1));
    char* noValueText = BdatGetStrByTableKey("MNU_shop", "name", 0xf);
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", noValueText);
    }
    rec.valueType = BdatGetU8Direct(skillList, "rvs_type", (u16)cat);
    rec.element = BdatGetU8Direct(skillList, "atr_type", (u16)cat);
    rec.color = 0xFFFFFFFF;
    switch (rec.element) {
        case cf::ELEMENT_FIRE: rec.color = 0xFF0000FF; break;
        case cf::ELEMENT_WATER: rec.color = 0x0000FFFF; break;
        case cf::ELEMENT_ELECTRIC: rec.color = 0xFFFF00FF; break;
        case cf::ELEMENT_ICE: rec.color = 0x00FFFFFF; break;
        case cf::ELEMENT_WIND: rec.color = 0x00FF00FF; break;
        case cf::ELEMENT_EARTH: rec.color = 0x775544FF; break;
    }
    sprintf(rec.text, "%s", BdatGetStrDirect(skillList, "rvs_caption", (u16)cat));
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
                    case CItemBoxGemRec::VALUE_NUMBER: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxGemRec::VALUE_NUMBER_2: sprintf(tagText, "<col=red>%s<col=def>", rec.value); break;
                    case CItemBoxGemRec::VALUE_PERCENT:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (wide) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                // The other way round than in GetItemName, so the chance is that of another rank. Nobody shows this text.
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 r = BdatGetU8Direct(skillList, labels[rec.rank], (u16)cat);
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

CItemBoxCollectRec CItemBoxInfo2::BuildCollectRec(u16 item) {
    BdatHeader* tbl = ::cf::CfBdat::spItmCollectListFileData;
    BdatGetItemType(item);
    u16 cat = BdatGetItemId(item);
    CItemBoxCollectRec r;
    r.type = BdatGetU8Direct(tbl, "type", cat);
    r.typeName = BdatGetStrByTableKey("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", cat);
    if (r.mapId == 0x1A) {
        r.mapName = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxArtsBookRec CItemBoxInfo2::BuildArtsBookRec(u16 item) {
    BdatHeader* global = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    CItemBoxArtsBookRec rec;
    rec.category = BdatGetU8Direct(global, "memory_type", id);
    u8 count = BdatGetU8Direct(global, "pc_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 a = getPartyPcId(i);
        rec.selected[(u8)i] = a == (u8)count;
    }
    u8 key = BdatGetU8Direct(global, "get_arts", id);
    u8 val = BdatGetU8ByTableKey("pc_arts", "idx", (u8)key);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)count);
    u8 cat = (u8)lookup->getWeaponType();
    rec.learned = false;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[cat].arts[val];
    switch (rec.category) {
        case CItemBoxArtsBookRec::BOOK_LEARN: if (entry->mLevel != 0) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT: if ((entry->mFlags >> 7) & 1) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH: if ((entry->mFlags >> 6) & 1) rec.learned = true; break;
    }
    return rec;
}
// As CItemBoxInfo::BuildCrystalRec without the skill ids.
CItemBoxCrystalRec CItemBoxInfo2::BuildCrystalRec(u16 item, CItemData* data) {
    CItemData* p = data != nullptr ? data : nullptr;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = p->getImpl()->getRank(p);
    CItemBoxCrystalRec rec;
    rec.rank = rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 n = (u16)p->getImpl()->getSlotSkillId(p, (u8)i);
        if ((s32)n > 0) {
            rec.names[rec.count] =
                BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", n);
            rec.values[rec.count] = p->getImpl()->getSlotSkillValue(p, (u8)i);
            rec.count++;
        }
    }
    return rec;
}

// Values of a weapon and the members that can use it.
void CItemBoxInfo2::ShowWeapon(u16 itemId, CItemData* data, u8 partyIndex) {
    ClearWeapon();
    CItemBoxWeaponRec local = BuildWeaponRec(itemId);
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
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && (data != nullptr || itemId != 0)) {
            u8 slot = (u8)getPartyPcId((u8)i);
            if (slot != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
                CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[5]);
                if (item != nullptr && item->mBits != 0) {
                    if (data == item || itemId == (u32)(item->mWord.mId)) {
                        char label[0x20];
                        sprintf(label, "pic_eq%02d", (u8)i + 1);
                        u8 otherSlot = getPartyPcId(partyIndex);
                        TPLPalette* tex;
                        if ((s32)slot == (s32)otherSlot) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                        }
                        if (tex == nullptr) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                        }
                        if (tex != nullptr) {
                            PaneSetTexPaletteByName(mpLayout, label, tex);
                        }
                    }
                }
            }
        }
    }
}

// Values of a piece of armour and the members that can wear it.
void CItemBoxInfo2::ShowArmour(u16 itemId, CItemData* data, u8 partyIndex) {
    ClearArmour();
    CItemBoxArmourRec record = BuildArmourRec(itemId);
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
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (flag != 0 && (data != nullptr || itemId != 0)) {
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
                if (item != nullptr && item->mBits != 0) {
                    if (data == item || itemId == (item->mWord.mId)) {
                        char bufName[0x20];
                        sprintf(bufName, "pic_eq%02d", (u8)i + 1);
                        TPLPalette* tex;
                        if (slot == getPartyPcId(partyIndex)) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_reg00_eq01.tpl", nullptr));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_reg00_eq00.tpl", nullptr));
                        }
                        if (tex == nullptr) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(tagHi + 0x6d67, "mf00_com00_dmy.tpl", nullptr));
                        }
                        if (tex != nullptr) {
                            PaneSetTexPaletteByName(mpLayout, bufName, tex);
                        }
                    }
                }
            }
        }
    }
}
// Whether an arts book still teaches something, and the member it is for.
void CItemBoxInfo2::ShowArtsBook(u16 itemId) {
    ClearArtsBook();
    ClearArmour();
    CItemBoxArtsBookRec local = BuildArtsBookRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (local.learned) row = 0x2b;
    char* label = BdatGetStrByTableKey(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, nullptr);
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
        dimA.a = mHighlightBlack.a;
        GXColorS10 dimB;
        dimB.r = dimB.g = dimB.b = 0;
        dimB.a = mHighlightWhite.a;
        GXColorS10 colors[2] = {
            flag ? mHighlightBlack : dimA,
            flag ? mHighlightWhite : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
    }
}
// Values of a gem. All members can use it.
void CItemBoxInfo2::ShowGem(u16 itemId, CItemData* data, u8 partyIndex) {
    ClearGem();
    ClearArmour();
    CItemBoxGemRec vals = BuildGemRec(itemId, data);
    char textBuf[0x20];

    LayoutSetTextBoxFmtValue(mpLayout, "txt_value50", vals.rankName, nullptr);
    if ((s8)vals.value[0] == 0x30) {
        LayoutSetTextBoxFmtValue(mpLayout, "txt_value51", "", nullptr);
    } else {
        if (vals.valueType != CItemBoxGemRec::VALUE_NONE) {
            if (vals.valueType >= CItemBoxGemRec::VALUE_PERCENT &&
                vals.valueType <= CItemBoxGemRec::VALUE_PERCENT_2) {
                sprintf(textBuf, "%s%s", vals.value,
                        BdatGetStrByTableKey("MNU_item", "name", 0x21));
            } else {
                sprintf(textBuf, "%s ", vals.value);
            }
        } else {
            sprintf(textBuf, "%s ", vals.value);
        }
        LayoutSetTextBoxText(mpLayout, "txt_value51", textBuf, nullptr);
    }

    CItemData* item = data != nullptr ? data : nullptr;
    const char* txt;
    if (data != nullptr) {
        txt = item->getImpl()->getName(item);
    } else {
        txt = BuildItemNameStr(itemId);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para51", txt, nullptr);

    u16 cat;
    if (data != nullptr) {
        cat = item->getImpl()->getSkillId(item);
    } else {
        cat = BdatGetItemId(itemId);
    }
    u8 st = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)cat);
    char* label = BdatGetStrByTableKey("MNU_item", "name", (u8)st + 0x15);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52", label, nullptr);

    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        sprintf(textBuf, "pic_pc%02d", (u8)i + 1);
        PaneSetVtxColorByName(mpLayout, textBuf, -1);
        GXColorS10 colors[2] = { mHighlightBlack, mHighlightWhite };
        sprintf(textBuf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(textBuf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (data == nullptr) continue;
        int slot = getPartyPcId(i);
        if (slot == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(slot);
        // Equipment kinds and the member's equipped ids, weapon first.
        u8 kinds[6] = { 2, 4, 5, 6, 7, 8 };
        s16 ids[6] = { member->equip.items[5], member->equip.items[0], member->equip.items[1],
                       member->equip.items[2], member->equip.items[3], member->equip.items[4] };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* cand = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (cand == nullptr || cand->mBits == 0) continue;
            u8 cnt = cand->getImpl()->getSlotNum(cand);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int itemVal =
                    cand->getImpl()->getSlotGemId(cand, (u8)k);
                CItemData* hit = CItemBlock::getKindItem(ITEM_KIND_GEM, itemVal);
                if (hit == nullptr || hit->mBits == 0 || data != hit) continue;
                char buf2[0x20];
                sprintf(buf2, "pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (slot == getPartyPcId(partyIndex)) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                } else {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                }
                if (tex == nullptr) {
                    tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                }
                if (tex != nullptr) {
                    PaneSetTexPaletteByName(mpLayout, buf2, tex);
                }
            }
        }
    }
}
// Type and area of a collectable.
void CItemBoxInfo2::ShowCollectable(u16 itemId) {
    ClearCollectable();
    ClearArmour();
    CItemBoxCollectRec rec = BuildCollectRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value60", rec.typeName, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value61", rec.mapName, nullptr);
}
union CItemBoxSlotRecAny {
    CItemBoxCrystalRec rec;
    u32 w[9];
};
// Rank and skills of a crystal.
void CItemBoxInfo2::ShowCrystal(u16 itemId, CItemData* data) {
    ClearCrystal();
    ClearArmour();
    CItemBoxCrystalRec cur = BuildCrystalRec(itemId, data);
    ml::FixStr<32> text(false);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value30", cur.rankName, nullptr);
    for (u8 i = 0; i < cur.count; i++) {
        char paneName[0x20];
        sprintf(paneName, "txt_para%02d", i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, paneName, cur.names[i], nullptr);
        text.clear();
        sprintf(paneName, "txt_value%02d", i + 0x1f);
        text.format("%d%s", cur.values[i],
                    BdatGetStrByTableKey("MNU_item", "name", 0x21));
        LayoutSetTextBoxFmtValue(mpLayout, paneName, text.c_str(), nullptr);
    }
}

void CItemBoxInfo2::ClearWeapon() {
    u32 idx;
    s16 zero = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        idx = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        GXColorS10 blackColor;
        blackColor.b = zero;
        blackColor.a = mHighlightBlack.a;
        blackColor.g = zero;
        blackColor.r = zero;
        GXColorS10 whiteColor;
        whiteColor.b = zero;
        whiteColor.a = mHighlightWhite.a;
        whiteColor.g = zero;
        whiteColor.r = zero;
        GXColorS10 args[2] = {blackColor, whiteColor};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                material->SetTevColor((u8)j, args[(u8)j]);
            }
        }
        sprintf(buf, "pic_eq%02d", idx);
        TPLPalette* tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (tex != nullptr) {
            PaneSetTexPaletteByName(mpLayout, buf, tex);
        }
    }
}

void CItemBoxInfo2::ClearArmour() {
    u32 slot;
    s16 shade = 0;
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value08", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value09", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_slotValueBlack, &itemBoxInfo_slotValueWhite);
    for (u32 index = 0; (u8)index < (u8)getPartyCount(); index++) {
        slot = (u8)index + 1;
        char text[0x20];
        sprintf(text, "pic_pc%02d", slot);
        PaneSetVtxColorByName(mpLayout, text, 0x777777ff);
        GXColorS10 colorA;
        colorA.b = shade;
        colorA.a = mHighlightBlack.a;
        colorA.g = shade;
        colorA.r = shade;
        GXColorS10 colorB;
        colorB.b = shade;
        colorB.a = mHighlightWhite.a;
        colorB.g = shade;
        colorB.r = shade;
        GXColorS10 args[2] = {colorA, colorB};
        sprintf(text, "pic_pcbs%02d", slot);
        nw4r::lyt::Pane* pPane = mpLayout->GetRootPane()->FindPaneByName(text, true);
        if (pPane != nullptr) {
            nw4r::lyt::Material* pMaterial = pPane->GetMaterial();
            for (u32 k = 0; k < 2; k++) {
                pMaterial->SetTevColor((u8)k, args[(u8)k]);
            }
        }
        sprintf(text, "pic_eq%02d", slot);
        TPLPalette* texId = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (texId != nullptr) {
            PaneSetTexPaletteByName(mpLayout, text, texId);
        }
    }
}
void CItemBoxInfo2::ClearGemSlots() {
    u32 index;
    for (u32 i = 0; i < 3; i++) {
        index = (u8)i + 1;
        char buf[0x20];
        sprintf(buf, "pic_ethcol%02d", index);
        nw4r::lyt::Pane* r = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        r->SetVisible(false);
        sprintf(buf, "txt_ethvalue%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
        sprintf(buf, "txt_eth%02d", index);
        LayoutSetTextBoxFmtValue(mpLayout, buf, "", nullptr);
    }
}
void CItemBoxInfo2::ClearArtsBook() {
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", "", nullptr);
    u32 idx;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        idx = (u32)((u8)i + 1);
        char buf[0x20];
        sprintf(buf, "pic_pc%02d", idx);
        PaneSetVtxColorByName(mpLayout, buf, 0x777777ff);
        // Selection colours: only the alpha of each highlight colour is kept.
        s16 zero = 0;
        GXColorS10 blackColor;
        blackColor.b = zero;
        blackColor.a = mHighlightBlack.a;
        blackColor.g = zero;
        blackColor.r = zero;
        GXColorS10 whiteColor;
        whiteColor.b = zero;
        whiteColor.a = mHighlightWhite.a;
        whiteColor.g = zero;
        whiteColor.r = zero;
        GXColorS10 args[2] = {blackColor, whiteColor};
        sprintf(buf, "pic_pcbs%02d", idx);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, args[(u8)j]);
            }
        }
    }
}

void CItemBoxInfo2::ClearGem() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value50",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value51",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para52",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_para51",
                  "", nullptr);
}

void CItemBoxInfo2::ClearCollectable() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value60",
                  "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value61",
                  "", nullptr);
}

void CItemBoxInfo2::ClearCrystal() {
    LayoutSetTextBoxFmtValue(mpLayout,
                  "txt_value30",
                  "", nullptr);
    for (u32 i = 0; i < 4; i++) {
        char buf[0x20];
        sprintf(buf, "txt_para%02d", (u8)i * 2 + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", nullptr);
        sprintf(buf, "txt_value%02d", (u8)i + 0x1f);
        LayoutSetTextBoxFmtValue(mpLayout, buf,
                      "", nullptr);
    }
}

// Shows the faces of the party, all dark.
void CItemBoxInfo2::ShowMembers() {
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
            TPLPalette* found = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(tag, tplName, nullptr));
            if (found != nullptr) {
                idx = (u32)((u8)i + 1);
                char buf[0x20];
                sprintf(buf, "pic_pc%02d", idx);
                nw4r::lyt::Pane* pane2 = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                PaneSetTexPalette(pane2, found);
                PaneSetVtxColorAll(pane2, 0x777777ffu);
                // Selection colours: only the alpha of each highlight colour is kept.
                s16 zero = 0;
                GXColorS10 blackColor;
                blackColor.b = zero;
                blackColor.a = mHighlightBlack.a;
                blackColor.g = zero;
                blackColor.r = zero;
                GXColorS10 whiteColor;
                whiteColor.b = zero;
                whiteColor.a = mHighlightWhite.a;
                whiteColor.g = zero;
                whiteColor.r = zero;
                GXColorS10 args[2] = {blackColor, whiteColor};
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
// Ready once the layout and the icons are loaded.
void CItemBoxInfo2::OnFileLoaded() {
    if (mpLayout == nullptr || mTexArcResAcc == nullptr) {
        return;
    }
    mReady = 1;
    mActive = 1;
}

// The same as CItemBoxInfoEntry; the original has one for each of the two classes.
struct ItemBoxInfoCopy {
    ItemBoxInfoCopy(unsigned short id = 0, unsigned int v = 0, unsigned char skillRank = 0);

    unsigned short skillId;
    unsigned int value;
    unsigned char rank;
};

void CItemBoxInfo2::ShowMemberStats(u16 itemId, CItemData* data, u8 partyIndex, u32 canEquip) {
    ml::FixStr<32> str;
    // ---- type (main switch key) ----
    u8 type = (u8)BdatGetItemType(itemId);

    cf::CtrlObjectParamPartyIds partyData = cf::CtrlObjectParamWork::getSlots()->ids;
    for (u32 row = 0; row < 2; row++) {
        for (u32 col = 0; col < 3; col++) {
            u8 id = (u8)partyData.battle[(u8)col];
            if (id != 0) {
                cf::CfObjectActor* actor = findPcByDataId(id);
                if (actor != nullptr) {
                    actor->updateStats(nullptr);
                }
            }
        }
    }

    // ---- character setup ----
    u8 memberId = getPartyPcId(partyIndex);
    int member = memberId;
    cf::CtrlObjectParamEntry* charObj = cf::CtrlObjectParamWork::getCharEntry(memberId);
    if (findPcByDataId(member) == nullptr) {
        charObj->updateParam(1);
    }
    cf::CActorParam* stats = &charObj->mParam;

    // ---- HP values (clamped to 9999) ----
    s32 hp = (s32)stats->getHp();
    s32 maxHp = (s32)stats->getMaxHp();
    if (hp > 9999) hp = 9999;
    if (maxHp > 9999) maxHp = 9999;

    // ---- name / pane text ----
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para736", BdatGetStrDirect(::cf::CfBdat::spBtlPcListFileData, "name", member), nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value700", stats->getLevel());
    setLayoutTextBoxNumber(mpLayout, "txt_value702", stats->getTotalExp());
    LayoutSetTextBoxInt(mHpValue, hp);
    LayoutSetTextBoxInt(mMaxHpValue, maxHp);
    SetLayoutSelfText(mHpSeparator, BdatGetStrByTableKey("MNU_item", "name", 0x82), nullptr);

    // ---- stat sub-objects ----
    cf::CActorStats* totalStats = stats->getTotalStats();
    cf::CActorStats* tableStats = stats->getTableStats();
    cf::CActorStatRates* rateBonus = stats->getRateBonusSum();
    charObj->equip.getStats(5);

    // ---- arts sum ----
    s32 weightSum = (s32)SumArmorWeight(member, 0);
    u32 weightReduction = GetSkillBonus(member, 0x97);
    if (weightReduction != 0) {
        weightSum = weightSum - (s32)weightReduction;
        if (weightSum < 0) weightSum = 0;
    }

    // ---- stat bars (display formula) ----
    s32 ether = (s32)(0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)(totalStats->eth + GetGemEffect(member, 0x21, 0))));
    s32 strength = (s32)(0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, 0x1, 0))));
    s16 etherDefense = 0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, 0)));
    s16 agility = (0.01f * ((100.0f + (f32)rateBonus->agi) * (f32)(totalStats->agi + GetGemEffect(member, 0x41, 0) - weightSum)));
    s32 defense = (s32)(0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, 0))));
    s32 critRate = (s32)(0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member, 0x54, 0))));
    // Nothing shows maxHpStat, but retail works it out.
    s16 maxHpStat = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp +
        GetGemEffect(member, 0x11, 0)))));

    // With skill 0x30 the bars are worked out again.
    if (HasNoGem(member, 0)) {
        s32 equipBonus = GetSkillBonus(member, 0x30);
        if (equipBonus != 0) {
            ether = (s32)(0.01f * ((100.0f + (f32)rateBonus->eth + (f32)equipBonus) * (f32)(totalStats->eth + GetGemEffect(member,
                0x21, 0))));
            strength = (s32)(0.01f * ((100.0f + (f32)rateBonus->str + (f32)equipBonus) * (f32)(totalStats->str + GetGemEffect(member,
                0x1, 0))));
            agility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)equipBonus) *
                (f32)(totalStats->agi + GetGemEffect(member, 0x41, 0) - weightSum)));
            maxHpStat = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (equipBonus + GetGemEffect(member, 0x11, 0))))));
        }
    }

    // ---- current weapon block ----
    {
        CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
        if (weapon != nullptr && weapon->mBits != 0) {
            CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
            s32 attackLow = (s16)strength + CalcDamageLow(member, (u16)weaponStats.damageLow, 0);
            s32 attackHigh = (s16)strength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, 0);
            if (attackLow > attackHigh) attackLow = attackHigh;
            str.format("%d%s%d", attackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), attackHigh);
            SetLayoutSelfText(mAttackValue, str.c_str(), nullptr);
        }

        // ---- numbers ----
        if (agility <= 0) agility = 1;
        LayoutSetTextBoxInt(mStrengthValue, (s16)strength);
        LayoutSetTextBoxInt(mAgilityValue, (s16)agility);
        LayoutSetTextBoxInt(mEtherValue, (s16)ether);
        LayoutSetTextBoxInt(mDefenseValue, (s16)defense);
        LayoutSetTextBoxInt(mEtherDefenseValue, etherDefense);
        char* percentSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
        str.format("%d%s", (s16)critRate, percentSuffix);
        SetLayoutSelfText(mCritRateValue, str.c_str(), nullptr);
        str.format("%d%s", totalStats->guardRate, percentSuffix);
        SetLayoutSelfText(mGuardRateValue, str.c_str(), nullptr);

        // ---- 20x color application ----
        GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
        GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
        GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
        GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
        PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
        PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
        PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);
    }

    // ---- stat panel (canEquip != 0, type in {2,4,5,6,7,8}) ----
    if (canEquip != 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        s32 oldEquipBonus = 0;
        s32 newEquipBonus = 0;
        if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, 0x30);
        if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, 0x30);

        // row A: 0x21 -> panes 0x60/0x64
        s16 strengthDelta = 0;
        {
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, 0))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, itemId))));
            s16 etherDelta = (s16)(newEther - oldEther);
            LayoutSetTextBoxInt(mEtherValue, newEther);
            ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);
        }

        // row B: 0x1 -> panes 0x50/0x54
        {
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, itemId))));
            strengthDelta = (s16)(newStrength - oldStrength);
            LayoutSetTextBoxInt(mStrengthValue, newStrength);
            ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);
        }

        // row C: 0x41 -> panes 0x58/0x5C
        {
            s16 agilityBase = totalStats->agi;
            s32 weightSum = SumArmorWeight(member, 0);
            s32 weightReduction = GetSkillBonus(member, 151);
            if (weightReduction != 0) {
                weightSum -= weightReduction;
                if (weightSum < 0) weightSum = 0;
            }
            agilityBase -= (s16)weightSum;
            if (agilityBase <= 0) agilityBase = 1;
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) * (f32)(agilityBase + GetGemEffect(member,
                0x41, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)newEquipBonus) * (f32)(agilityBase + GetGemEffect(member,
                0x41, itemId))));
            s16 agilityDelta = (s16)(newAgility - oldAgility);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }

        // row D: 0x11 + RoundHalfAway0 -> panes 0x40/0x48
        {
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, 0x11, 0))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, 0x11, itemId))))));
            if (oldMaxHp > 9999) oldMaxHp = 9999;
            if (newMaxHp > 9999) newMaxHp = 9999;
            s16 maxHpDelta = (s16)(newMaxHp - oldMaxHp);
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
            GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
            GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
            GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
            if (maxHpDelta < 0) {
                labelBlack = itemBoxInfo_labelDownBlack;
                labelWhite = itemBoxInfo_labelDownWhite;
                valueBlack = itemBoxInfo_valueDownBlack;
                valueWhite = itemBoxInfo_valueDownWhite;
            } else if (maxHpDelta > 0) {
                labelBlack = itemBoxInfo_labelUpBlack;
                labelWhite = itemBoxInfo_labelUpWhite;
                valueBlack = itemBoxInfo_valueUpBlack;
                valueWhite = itemBoxInfo_valueUpWhite;
            }
            PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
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
            CItemBoxWeaponRec oldWeapon = BuildWeaponRec(GetFilledItemId(item));
            CItemBoxWeaponRec newWeapon = BuildWeaponRec(itemId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, 0x30);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, itemId))));
            // oldAttackLow is not used, but retail works it out.
            s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)oldWeapon.damageLow, 0);
            s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)oldWeapon.damageHigh, 0);
            s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)newWeapon.damageLow, itemId);
            s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)newWeapon.damageHigh, itemId);
            if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
            s16 attackDelta = (s16)(newAttackHigh - oldAttackHigh);
            newWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldWeapon.etherDefense) + newWeapon.etherDefense + GetGemEffect(member, 0x31, itemId))));
            oldWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member,
                0x31, 0))));
            newWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldWeapon.defense) + newWeapon.defense + GetGemEffect(member, 0x51, itemId))));
            oldWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, 0))));
            newWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                (f32)((totalStats->critRate - oldWeapon.critRate) + newWeapon.critRate + GetGemEffect(member, 0x54, itemId))));
            oldWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member,
                0x54, 0))));
            s16 defenseDelta = (s16)(newWeapon.defense - oldWeapon.defense);
            s16 etherDefenseDelta = (s16)(newWeapon.etherDefense - oldWeapon.etherDefense);
            s16 critRateDelta = (s16)(newWeapon.critRate - oldWeapon.critRate);
            s16 guardRateDelta = (s16)(newWeapon.guardRate - oldWeapon.guardRate);
            if (canEquip == 0) {
                attackDelta = 0;
                defenseDelta = 0;
                etherDefenseDelta = 0;
                critRateDelta = 0;
                guardRateDelta = 0;
            }
            str.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
            SetLayoutSelfText(mAttackValue, str.c_str(), nullptr);
            bool showOld = canEquip == 0;
            LayoutSetTextBoxInt(mDefenseValue, showOld ? oldWeapon.defense : newWeapon.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, showOld ? oldWeapon.etherDefense : newWeapon.etherDefense);
            const char* percentSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
            str.format("%d%s", showOld ? oldWeapon.critRate : newWeapon.critRate, percentSuffix);
            SetLayoutSelfText(mCritRateValue, str.c_str(), nullptr);
            str.format("%d%s", (s32)totalStats->guardRate + (s32)guardRateDelta, BdatGetStrByTableKey("MNU_item", "name", 0x80));
            SetLayoutSelfText(mGuardRateValue, str.c_str(), nullptr);
            // delta colors (5 rows)
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
            ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);
            ITEMBOX_DELTA_COLOR(mGuardRateValue, mGuardRateLabel, guardRateDelta);
        } else {
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(itemId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, itemId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, 0x30);
            // arm-type scaling of the entry value pairs
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            switch (oldArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, 0x24);
                    if (v != 0) {
                        oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(itemId));
            switch (newArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, 0x24);
                    if (v != 0) {
                        newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            // weight
            s32 weightReduction = GetSkillBonus(member, 0x97);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] +
                charObj->equip.items[3] + charObj->equip.items[4]);
            if (slotSum <= -5) {
                GetSkillBonus(member, 0x1A);
            }
            // bars (armor stat pair updates)
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, 0x31, itemId))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, 0))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, 0x51, itemId))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, 0))));
            s16 defenseDelta = (s16)(newArmor.defense - oldArmor.defense);
            s16 etherDefenseDelta = (s16)(newArmor.etherDefense - oldArmor.etherDefense);
            s16 agilityDelta;
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, 0x41, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                0x41, itemId))));
            if (oldAgility <= 0) oldAgility = 1;
            if (newAgility <= 0) newAgility = 1;
            agilityDelta = (s16)(newAgility - oldAgility);
            s32 attackDelta = 0;
            // embedded weapon block
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, 0))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, itemId))));
                s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, 0); // not used
                s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, 0);
                s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, itemId);
                s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, itemId);
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                attackDelta = newAttackHigh - oldAttackHigh;
                str.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
                SetLayoutSelfText(mAttackValue, str.c_str(), nullptr);
            }
            // numbers
            LayoutSetTextBoxInt(mDefenseValue, newArmor.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newArmor.etherDefense);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            // delta colors (4 rows)
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }

    } else if (canEquip == 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        if (type != ITEM_KIND_WEAPON && CanWearArmour(member, itemId)) {
            s16 slotId = 0;
            switch (type) {
                case ITEM_KIND_HEAD: slotId = charObj->equip.items[0]; break;
                case ITEM_KIND_BODY: slotId = charObj->equip.items[1]; break;
                case ITEM_KIND_ARM: slotId = charObj->equip.items[2]; break;
                case ITEM_KIND_WAIST: slotId = charObj->equip.items[3]; break;
                case ITEM_KIND_LEGG: slotId = charObj->equip.items[4]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, slotId);
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(itemId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, itemId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, 0x30);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, 0x30);
            // The three values without the new item (oldEther, oldStrength, oldMaxHp) are not used, but retail works them out.
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, 0))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, 0x21, itemId))));
            LayoutSetTextBoxInt(mEtherValue, (s16)newEther);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, 0x1, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, 0x1, itemId))));
            LayoutSetTextBoxInt(mStrengthValue, (s16)newStrength);
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, 0x11, 0))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, 0x11, itemId))))));
            if (newMaxHp > 9999) newMaxHp = 9999;
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            // arm-type scaling of entry value pairs
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            switch (oldArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, 0x24);
                    if (v != 0) {
                        oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(itemId));
            switch (newArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, 0xD);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, 0x24);
                    if (v != 0) {
                        newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, 0xC);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, 0xB);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            // weight
            s32 weightReduction = GetSkillBonus(member, 0x97);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[0] + charObj->equip.items[1] + charObj->equip.items[2] +
                charObj->equip.items[3] + charObj->equip.items[4]);
            if (slotSum <= -5) {
                GetSkillBonus(member, 0x1A);
            }
            // bars (armor stat pair updates)
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, 0x31, itemId))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, 0x31, 0))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, 0x51, itemId))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, 0x51, 0))));
            // oldAgility is not used, but retail works it out.
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, 0x41, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                0x41, itemId))));
            if (newAgility <= 0) newAgility = 1;
            // embedded weapon block
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[5]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, 0))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, 0x1, itemId))));
                s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, 0); // not used
                s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, 0);
                s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)weaponStats.damageLow, itemId);
                s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)weaponStats.damageHigh, itemId);
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                str.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
                SetLayoutSelfText(mAttackValue, str.c_str(), nullptr);
            }
            // numbers
            LayoutSetTextBoxInt(mDefenseValue, newArmor.defense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newArmor.etherDefense);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            // 20x color application (selected palette A8/B0/C8/D0)
            GXColorS10 labelBlack = itemBoxInfo_slotValueBlack;
            GXColorS10 labelWhite = itemBoxInfo_slotValueWhite;
            GXColorS10 valueBlack = itemBoxInfo_nameValueBlack;
            GXColorS10 valueWhite = itemBoxInfo_nameValueWhite;
            PaneSetTevColors(mHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mMaxHpValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpSeparator, &valueBlack, &valueWhite);
            PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
            PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
            PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);

        } else {
        // ---- simple path ----
        GXColorS10 labelBlack = itemBoxInfo_slotValueBlack;
        GXColorS10 labelWhite = itemBoxInfo_slotValueWhite;
        GXColorS10 valueBlack = itemBoxInfo_nameValueBlack;
        GXColorS10 valueWhite = itemBoxInfo_nameValueWhite;
        SetLayoutSelfText(mHpValue, "", nullptr);
        SetLayoutSelfText(mMaxHpValue, "", nullptr);
        SetLayoutSelfText(mHpSeparator, "", nullptr);
        PaneSetTevColors(mHpLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mStrengthValue, "", nullptr);
        PaneSetTevColors(mStrengthValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mStrengthLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mAgilityValue, "", nullptr);
        PaneSetTevColors(mAgilityValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAgilityLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mEtherValue, "", nullptr);
        PaneSetTevColors(mEtherValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mAttackValue, "", nullptr);
        PaneSetTevColors(mAttackValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mAttackLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mDefenseValue, "", nullptr);
        PaneSetTevColors(mDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mDefenseLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mEtherDefenseValue, "", nullptr);
        PaneSetTevColors(mEtherDefenseValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mEtherDefenseLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mCritRateValue, "", nullptr);
        PaneSetTevColors(mCritRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mCritRateLabel, &labelBlack, &labelWhite);
        SetLayoutSelfText(mGuardRateValue, "", nullptr);
        PaneSetTevColors(mGuardRateValue, &valueBlack, &valueWhite);
        PaneSetTevColors(mGuardRateLabel, &labelBlack, &labelWhite);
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
        if (itemW != nullptr) {
            u8 cnt = itemW->getImpl()->getSlotNum(itemW);
            for (u8 i = 0; i < 3; i++) {
                ItemBoxInfoCopy slotEntry;
                if (i < cnt) {
                    CItemRec* e = itemW->getImpl()->getSlotGem(itemW, i);
                    if (e != nullptr) {
                        slotEntry = ItemBoxInfoCopy(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                listA[listIdxA++] = slotEntry;
                if (type != ITEM_KIND_WEAPON) {
                    listB[listIdxB++] = slotEntry;
                }
            }
        }
        // weapon: its gem slots, or blanks without a candidate
        if (type == ITEM_KIND_WEAPON) {
        if (canEquip != 0) {
            u8 cnt = BdatGetU8Direct(::cf::CfBdat::getItmWpnList(), "jwl_slot", BdatGetItemId(itemId));
            for (u8 i = 0; i < 3; i++) {
                ItemBoxInfoCopy slotEntry;
                if (i < cnt) {
                    char buf[0x20];
                    sprintf(buf, "jwl_skill%d", i + 1);
                    u16 gemId = BdatGetU16Direct(::cf::CfBdat::getItmWpnList(), buf, BdatGetItemId(itemId));
                    u16 skillId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", gemId);
                    u8 percent = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemId);
                    u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", gemId);
                    if (gemId != 0) {
                        slotEntry = ItemBoxInfoCopy(skillId, percent, rank);
                    }
                }
                listB[listIdxB++] = slotEntry;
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
                ItemBoxInfoCopy slotEntry;
                CItemData* item = items[i];
                if (item != nullptr) {
                    if ((u8)item->getImpl()->getSlotNum(item) != 0) {
                        CItemRec* e = item->getImpl()->getSlotGem(item, 0);
                        if (e != nullptr) {
                            slotEntry = ItemBoxInfoCopy(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                        }
                    }
                }
                listA[listIdxA++] = slotEntry;
                if (type != slotTypes[i]) {
                    listB[listIdxB++] = slotEntry;
                }
                if (type == slotTypes[i]) {
                    ItemBoxInfoCopy added;
                    if (canEquip != 0) {
                        if (BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "jwl_slot", BdatGetItemId(itemId)) != 0) {
                            u16 gemId = BdatGetU16Direct(::cf::CfBdat::getItmEquipList(), "jwl_skill1", BdatGetItemId(itemId));
                            u16 skillId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", gemId);
                            u8 percent = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemId);
                            u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", gemId);
                            if (gemId != 0) {
                                added = ItemBoxInfoCopy(skillId, percent, rank);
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
        u16 oldIds[8] = {0};
        s32 oldValues[8] = {0};
        u8 oldRanks[8] = {0};
        u16 newIds[8] = {0};
        s32 newValues[8] = {0};
        u8 newRanks[8] = {0};
        u8 oldCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listA[i].skillId;
            u32 val = listA[i].value;
            u8 flag = listA[i].rank;
            if (id == 0) {
                oldIds[oldCount] = id;
                oldValues[oldCount] = val;
                oldRanks[oldCount] = flag;
                oldCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < oldCount; j++) {
                        if (id == oldIds[j]) {
                            oldValues[j] += val;
                            for (u8 k = j + 1; k < oldCount; k++) {
                                if (id == oldIds[k]) oldValues[k] = oldValues[j];
                            }
                            found = 1;
                            oldIds[oldCount] = id;
                            oldValues[oldCount] = oldValues[j];
                            oldRanks[oldCount] = flag;
                            oldCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    oldIds[oldCount] = id;
                    oldValues[oldCount] = val;
                    oldRanks[oldCount] = flag;
                    oldCount++;
                }
            }
        }
        // same for listB
        u8 newCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = listB[i].skillId;
            u32 val = listB[i].value;
            u8 flag = listB[i].rank;
            if (id == 0) {
                newIds[newCount] = id;
                newValues[newCount] = val;
                newRanks[newCount] = flag;
                newCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < newCount; j++) {
                        if (id == newIds[j]) {
                            newValues[j] += val;
                            for (u8 k = j + 1; k < newCount; k++) {
                                if (id == newIds[k]) newValues[k] = newValues[j];
                            }
                            found = 1;
                            newIds[newCount] = id;
                            newValues[newCount] = newValues[j];
                            newRanks[newCount] = flag;
                            newCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    newIds[newCount] = id;
                    newValues[newCount] = val;
                    newRanks[newCount] = flag;
                    newCount++;
                }
            }
        }
        for (u8 i = 0; i < 8; i++) {
            if (oldIds[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", oldIds[i]);
                if (oldValues[i] > cap) oldValues[i] = cap;
            }
            if (newIds[i] != 0) {
                u16 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", newIds[i]);
                if (newValues[i] > cap) newValues[i] = cap;
            }
        }

        // better/worse flags comparing listB vs listA
        u8 cmp[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = newIds[i];
            s32 compareValue = (s32)newValues[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = oldValues[j];
                    if (compareId == oldIds[j]) {
                        if (compareValue > listValue) cmp[i] = 1;
                        else if (compareValue < listValue) cmp[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) cmp[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = oldValues[i];
                if (compareId == oldIds[i]) {
                    if (compareValue > listValue) cmp[i] = 1;
                    else if (compareValue < listValue) cmp[i] = 2;
                    done = 1;
                }
                if (!done) cmp[i] = 1;
            }
        }
        // clear duplicate ids in listB
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = newIds[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == newIds[j]) newIds[j] = 0;
                }
            }
        }

        // pane name setup
        nw4r::lyt::Pane* root = mpLayout->GetRootPane()->FindPaneByName("nul_proportion", true);
        nw4r::lyt::Pane* layoutRoot = mpLayout->GetRootPane();
        char labelName[0x20];
        char valueName[0x20];
        for (u8 i = 0; i < 8; i++) {
            sprintf(labelName, "txt_para7%02d", i * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", i + 0x10);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
        }

        u8 row = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = newIds[i];
            s32 val = newValues[i];
            u8 flag = newRanks[i];
            u8 change = cmp[i];
            if (id == 0) continue;
            sprintf(labelName, "txt_para7%02d", row * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName(labelName, true);
            nw4r::math::VEC3 quad = ScalePaneWorldPos(labelPane, root, layoutRoot);
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            mPage.SetItemId((u8)idx, id);
            mPage.SetKind((u8)idx, ITEM_KIND_GEM);
            mPage.SetRank((u8)idx, flag);
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)val;
            }
            mPage.SetPos((u8)idx, quad);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), nullptr);
            if (val == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
            } else {
                u8 rvs = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (rvs != 0) {
                    if (rvs >= 3 && rvs <= 4) {
                        str.format("%d%s", (s32)val, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                    } else {
                        str.format("%d ", (s32)val);
                    }
                } else {
                    str.format("%d ", (s32)val);
                }
                LayoutSetTextBoxFmtValue(mpLayout, valueName, str.c_str(), nullptr);
                if (canEquip == 0) {
                    LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
                }
            }
            GXColorS10 labelBlack = itemBoxInfo_labelNeutralBlack;
            GXColorS10 labelWhite = itemBoxInfo_labelNeutralWhite;
            GXColorS10 valueBlack = itemBoxInfo_valueNeutralBlack;
            GXColorS10 valueWhite = itemBoxInfo_valueNeutralWhite;
            s32 cap = BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", id);
            if (val >= cap) {
                labelBlack = itemBoxInfo_labelSpecialBlack;
                labelWhite = itemBoxInfo_labelSpecialWhite;
                valueBlack = itemBoxInfo_valueSpecialBlack;
                valueWhite = itemBoxInfo_valueSpecialWhite;
            } else if (change == 1) {
                labelBlack = itemBoxInfo_labelUpBlack;
                labelWhite = itemBoxInfo_labelUpWhite;
                valueBlack = itemBoxInfo_valueUpBlack;
                valueWhite = itemBoxInfo_valueUpWhite;
            } else if (change == 2) {
                labelBlack = itemBoxInfo_labelDownBlack;
                labelWhite = itemBoxInfo_labelDownWhite;
                valueBlack = itemBoxInfo_valueDownBlack;
                valueWhite = itemBoxInfo_valueDownWhite;
            }
            if (canEquip == 0) {
                labelBlack = itemBoxInfo_slotValueBlack;
                labelWhite = itemBoxInfo_slotValueWhite;
                valueBlack = itemBoxInfo_nameValueBlack;
                valueWhite = itemBoxInfo_nameValueWhite;
            }
            PaneSetTevColors(mpLayout->GetRootPane()->FindPaneByName(labelName, true), &labelBlack, &labelWhite);
            PaneSetTevColors(mpLayout->GetRootPane()->FindPaneByName(valueName, true), &valueBlack, &valueWhite);
            row++;
        }
    }
}

ItemBoxInfoCopy::ItemBoxInfoCopy(unsigned short id, unsigned int v, unsigned char skillRank) {
    skillId = id;
    value = v;
    rank = skillRank;
}

s32 CItemBoxInfo2::CalcDamageLow(u16 member, s32 damage, u16 itemId) {
    s32 prod = damage * (GetGemEffect(member, 0x52, itemId) + GetSkillBonus2D(member) + 0x64);
    return 0.01f * prod;
}

s32 CItemBoxInfo2::CalcDamageHigh(u16 member, s32 damage, u16 itemId) {
    s32 prod = (GetGemEffect(member, 0x53, itemId) + GetSkillBonus2D(member) + 0x64) * damage;
    return 0.01f * prod;
}

u32 CItemBoxInfo2::GetSkillBonus2D(u32 member) {
    cf::CActorParamStatusTable* obj = &cf::CtrlObjectParamWork::getCharEntry((u8)member)->mStatusTable;
    if (obj->TestBit(0x2d) != 0) {
        return obj->SumValues(0x2d);
    }
    return 0;
}
// As CItemBoxInfo::GetGemEffect, but the candidate is only an item id: its fixed gems come
// from the item table.
s32 CItemBoxInfo2::GetGemEffect(u16 pcId, u32 skillId, u16 itemId) {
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
            if (itemId != 0 && slotByte == equipSlot) {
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
            } else if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; (u8)j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, (u8)j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != nullptr && r->mBits != 0) {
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
                        if (sub != nullptr) {
                            if (skillId == sub->mSlot.mId) {
                                result += (s16)sub->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (itemId != 0 && bytes[(u8)slot] == equipSlot) {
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

u32 CItemBoxInfo2::GetSkillBonus(u16 member, u32 skillId) {
    cf::CActorParamStatusTable* obj;
    u32 result = 0;
    obj = &cf::CtrlObjectParamWork::getCharEntry(member)->mStatusTable;
    if (obj->TestBit(skillId) != 0) {
        result = obj->SumValues(skillId);
    }
    return result;
}
u32 CItemBoxInfo2::CanWearArmour(u32 member, u16 itemId) {
    if (member == 0 || itemId == 0) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    return BdatGetU8Direct(g, buf, BdatGetItemId(itemId)) != 0;
}
// What the armour takes off the agility, with the new item in place of the one of its kind.
u32 CItemBoxInfo2::SumArmorWeight(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* g = ::cf::CfBdat::spItmEquipListFileData;
    u16 newType = itemId ? (u16)BdatGetItemType(itemId) : (u16)0;
    u16 newId = itemId ? (u16)BdatGetItemId(itemId) : (u16)0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = 4; i <= 8; i++) {
        u8 ii = (u8)i;
        if (ii == newType) continue;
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
        if (r == nullptr) continue;
        if (r->mBits == 0) continue;
        result += BdatGetU8Direct(g, "eva_rate", BdatGetItemId(r->mWord.mId));
    }
    if (itemId != 0) {
        result += BdatGetU8Direct(g, "eva_rate", newId);
    }
    return result;
}
// Whether the member's equipment, with the new item put on, holds no gem at all.
bool CItemBoxInfo2::HasNoGem(u16 pcId, u16 itemId) {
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
            if (itemId != 0 && slot == slotId) {
                count = BdatGetU8Direct(nameObj, "jwl_slot", nameId);
                for (u8 j = 0; j < count; j++) {
                    sprintf(buf, "jwl_skill%d", j + 1);
                    if (BdatGetU16Direct(nameObj, buf, nameId) != 0) return false;
                }
            } else if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 v = inst2->getSlotGemId(item, j);
                    if (v != -1) {
                        CItemData* r = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                        if (r != nullptr && r->mBits != 0) return false;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* sub = inst3->getSlotGem(item, j);
                        if (sub != nullptr && sub->mSlot.mId != 0) return false;
                    }
                }
            }
        } else {
            if (itemId != 0 && tbl[i] == slotId) {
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
    if (mArcFile == fh) {
        mMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x18000,
                                      "CItemBoxInfo2", 1);
        CLayoutRegionScope host(&mMemRegion);
        u8* data = mArcFile->getData();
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

        if (mKind != CItemBoxInfo::KIND_SELL && mKind != CItemBoxInfo::KIND_BUY) {
            mpLayout->GetRootPane()->FindPaneByName("nul_shop", true)->SetVisible(false);
        }
        if (mKind != CItemBoxInfo::KIND_EXCHANGE) {
            mpLayout->GetRootPane()->FindPaneByName("nul_excange", true)->SetVisible(false);
        }

        LayoutSetTextBoxFmtValue(mpLayout, "txt_para01", BdatGetStrByTableKey("MNU_item", "name", 10), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para04", BdatGetStrByTableKey("MNU_item", "name", 13), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para08", BdatGetStrByTableKey("MNU_item", "name", 17), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para10", BdatGetStrByTableKey("MNU_item", "name", 18), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para11", BdatGetStrByTableKey("MNU_item", "name", 12), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para22", BdatGetStrByTableKey("MNU_item", "name", 19), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para30", BdatGetStrByTableKey("MNU_item", "name", 24), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para50", BdatGetStrByTableKey("MNU_item", "name", 24), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para60", BdatGetStrByTableKey("MNU_item", "name", 36), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para61", BdatGetStrByTableKey("MNU_item", "name", 37), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para700", BdatGetStrByTableKey("MNU_item", "name", 112), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para702", BdatGetStrByTableKey("MNU_item", "name", 114), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para703", BdatGetStrByTableKey("MNU_item", "name", 115), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para705", BdatGetStrByTableKey("MNU_item", "name", 116), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para706", BdatGetStrByTableKey("MNU_item", "name", 121), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para708", BdatGetStrByTableKey("MNU_item", "name", 117), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para709", BdatGetStrByTableKey("MNU_item", "name", 123), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para710", BdatGetStrByTableKey("MNU_item", "name", 118), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para713", BdatGetStrByTableKey("MNU_item", "name", 119), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para716", BdatGetStrByTableKey("MNU_item", "name", 120), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para717", BdatGetStrByTableKey("MNU_item", "name", 126), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para23", BdatGetStrByTableKey("MNU_item", "name", 47), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_para704", BdatGetStrByTableKey("MNU_item", "name", 130), nullptr);

        if (mKind == CItemBoxInfo::KIND_SELL || mKind == CItemBoxInfo::KIND_BUY) {
            char* label = BdatGetStrByTableKey("MNU_item", "name", 3);
            ml::FixStr<32> caption;
            caption.format("%d%s", CItemBlock::getMoney(), label);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_gold01_00",
                          caption.c_str(), nullptr);
        } else if (mKind == CItemBoxInfo::KIND_EXCHANGE) {
            u8 kind = (u8)getNpcRace(mNpcId);
            char* s;
            if (kind == 0) {
                s = BdatGetStrByTableKey("MNU_relate", "name", 0x24);
            } else {
                s = BdatGetStrByTableKey("MNU_relate", "name", kind + 0x1F);
            }
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npctype", s, nullptr);
            char* name = BdatGetStrDirect(
                ::cf::CfBdat::spFldNpcListFileData, "name", mNpcId);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcname",
                          GetBdatNameByNumId(name), nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_npcframe",
                          BdatGetStrByTableKey("MNU_item", "name", 0x2d), nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange00",
                          "", nullptr);
            LayoutSetTextBoxFmtValue(mpLayout, "txt_excange01",
                          "", nullptr);
        }

        // Take the colours of the layout as they are; the renderers swap them per row.
        nw4r::lyt::Pane* highlightPane = mpLayout->GetRootPane()->FindPaneByName("pic_pcbs01", true);
        GXColorS10 highlightBlack = PaneGetTevColor(highlightPane, 0);
        mHighlightBlack = highlightBlack;
        GXColorS10 highlightWhite = PaneGetTevColor(highlightPane, 1);
        mHighlightWhite = highlightWhite;

        nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName("txt_para700", true);
        GXColorS10 labelBlack = PaneGetTevColor(labelPane, 0);
        itemBoxInfo_labelNeutralBlack = labelBlack;
        GXColorS10 labelWhite = PaneGetTevColor(labelPane, 1);
        itemBoxInfo_labelNeutralWhite = labelWhite;
        {
            s16 blackAlpha = itemBoxInfo_labelNeutralBlack.a;
            s16 whiteAlpha = itemBoxInfo_labelNeutralWhite.a;
            itemBoxInfo_labelUpBlack.a = blackAlpha;
            itemBoxInfo_labelUpWhite.a = whiteAlpha;
            itemBoxInfo_labelDownBlack.a = blackAlpha;
            itemBoxInfo_labelDownWhite.a = whiteAlpha;
            itemBoxInfo_labelSpecialBlack.a = blackAlpha;
            itemBoxInfo_labelSpecialWhite.a = whiteAlpha;
        }

        nw4r::lyt::Pane* valuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value700", true);
        GXColorS10 valueBlack = PaneGetTevColor(valuePane, 0);
        itemBoxInfo_valueNeutralBlack = valueBlack;
        GXColorS10 valueWhite = PaneGetTevColor(valuePane, 1);
        itemBoxInfo_valueNeutralWhite = valueWhite;
        {
            s16 blackAlpha = itemBoxInfo_valueNeutralBlack.a;
            s16 whiteAlpha = itemBoxInfo_valueNeutralWhite.a;
            itemBoxInfo_valueUpBlack.a = blackAlpha;
            itemBoxInfo_valueUpWhite.a = whiteAlpha;
            itemBoxInfo_valueDownBlack.a = blackAlpha;
            itemBoxInfo_valueDownWhite.a = whiteAlpha;
            itemBoxInfo_valueSpecialBlack.a = blackAlpha;
            itemBoxInfo_valueSpecialWhite.a = whiteAlpha;
        }

        nw4r::lyt::Pane* slotPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 slotBlack = PaneGetTevColor(slotPane, 0);
        itemBoxInfo_slotLabelBlack = slotBlack;
        GXColorS10 slotWhite = PaneGetTevColor(slotPane, 1);
        itemBoxInfo_slotLabelWhite = slotWhite;
        itemBoxInfo_slotValueBlack.a = itemBoxInfo_slotLabelBlack.a;
        itemBoxInfo_slotValueWhite.a = itemBoxInfo_slotLabelWhite.a;

        nw4r::lyt::Pane* namePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 nameBlack = PaneGetTevColor(namePane, 0);
        itemBoxInfo_nameLabelBlack = nameBlack;
        GXColorS10 nameWhite = PaneGetTevColor(namePane, 1);
        itemBoxInfo_nameLabelWhite = nameWhite;
        itemBoxInfo_nameValueBlack.a = itemBoxInfo_nameLabelBlack.a;
        itemBoxInfo_nameValueWhite.a = itemBoxInfo_nameLabelWhite.a;

        ShowMembers();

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
        mHpValue = cacheRoot->FindPaneByName("txt_value703", true);
        mHpLabel = cacheRoot->FindPaneByName("txt_para703", true);
        mMaxHpValue = cacheRoot->FindPaneByName("txt_value704", true);
        mHpSeparator = cacheRoot->FindPaneByName("txt_para704", true);
        mStrengthValue = cacheRoot->FindPaneByName("txt_value705", true);
        mStrengthLabel = cacheRoot->FindPaneByName("txt_para705", true);
        mAgilityValue = cacheRoot->FindPaneByName("txt_value708", true);
        mAgilityLabel = cacheRoot->FindPaneByName("txt_para708", true);
        mEtherValue = cacheRoot->FindPaneByName("txt_value710", true);
        mEtherLabel = cacheRoot->FindPaneByName("txt_para710", true);
        mAttackValue = cacheRoot->FindPaneByName("txt_value706", true);
        mAttackLabel = cacheRoot->FindPaneByName("txt_para706", true);
        mDefenseValue = cacheRoot->FindPaneByName("txt_value712", true);
        mDefenseLabel = cacheRoot->FindPaneByName("txt_para713", true);
        mEtherDefenseValue = cacheRoot->FindPaneByName("txt_value714", true);
        mEtherDefenseLabel = cacheRoot->FindPaneByName("txt_para716", true);
        mCritRateValue = cacheRoot->FindPaneByName("txt_value709", true);
        mCritRateLabel = cacheRoot->FindPaneByName("txt_para709", true);
        mGuardRateValue = cacheRoot->FindPaneByName("txt_value715", true);
        mGuardRateLabel = cacheRoot->FindPaneByName("txt_para717", true);

        OnFileLoaded();
        mArcFile = nullptr;
        mMemRegion.validateHeap();
        return true;
    }
    if (mIconFile == fh) {
        mIconMemRegion.createRegion(mtl::MemManager::getHandleMEM2(), 0x100,
                                      "CItemBoxInfo2Tex", 1);
        CLayoutRegionScope host(&mIconMemRegion);
        u8* texData = mIconFile->getData();
        mtl::MemManager::setMemInitFlag(false);
        nw4r::lyt::ArcResourceAccessor* acc2 = CLibLayout::createArcResourceAccessor();
        mTexArcResAcc = acc2;
        acc2->Attach(texData, "arc");
        OnFileLoaded();
        mIconFile = nullptr;
        mIconMemRegion.validateHeap();
        return true;
    }
    return false;
}

