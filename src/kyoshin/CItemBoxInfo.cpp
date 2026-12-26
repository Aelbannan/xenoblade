
#pragma push
#pragma optimize_for_size off
#include <nw4r/lyt/material.h>
#include <nw4r/ut/ut_PackedFont.h>
#pragma pop

#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include <cstring>
#include "kyoshin/cf/object/CActorParamSkillTable.hpp"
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
CColorS10 itemBoxInfo_captionBlack(0);
CColorS10 itemBoxInfo_captionWhite(0);
CColorS10 itemBoxInfo_captionOffBlack(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_captionOffWhite(0x80, 0x80, 0x80, 0);
CColorS10 itemBoxInfo_itemValueBlack(0);
CColorS10 itemBoxInfo_itemValueWhite(0);
CColorS10 itemBoxInfo_itemValueOffBlack(0xff, 0xff, 0xfa, 0);
CColorS10 itemBoxInfo_itemValueOffWhite(0x80, 0x80, 0x80, 0);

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

// The slots of the equipment: SLOT_HEAD to SLOT_WEAPON.
typedef cf::CtrlObjectParamEquipStats EquipSlots;

namespace nw4r { namespace lyt { class DrawInfo; } }

// Text about the skill in a slot: $1 in the caption stands for the value, $2 for the chance at
// the rank of the gem (columns percent_E to percent_S).
char* CItemBoxPage::GetSkillText(u8 index) {
    if (index >= 12) return nullptr;
    BdatHeader* skills;
    u16 skillId = mSkillIds[index];
    if (skillId == 0) return nullptr;
    u8 rank = mRanks[index];
    s16 value = mValues[index];
    skills = ::cf::CfBdat::spBtlSkillListFileData;
    char valueText[0x20];
    sprintf(valueText, "%d", value);
    u8 valueType = BdatGetU8Direct(skills, "rvs_type", skillId);
    char* caption = BdatGetStrDirect(skills, "rvs_caption", skillId);
    sprintf(mText.mSkillText, "%s", caption);
    bool spaced = IsPercentSpacedLanguage();
    char* scan = mText.mSkillText;
    while (*scan) {
        if (*scan == '$') {
            char coloredText[0x20];
            memset(coloredText, 0, sizeof(coloredText));
            switch (*++scan) {
            case '1':
                scan++;
                switch (valueType) {
                    case CItemBoxGemRec::VALUE_NUMBER: sprintf(coloredText, "<col=red>%s<col=def>", valueText); break;
                    case CItemBoxGemRec::VALUE_NUMBER_2: sprintf(coloredText, "<col=red>%s<col=def>", valueText); break;
                    case CItemBoxGemRec::VALUE_PERCENT:
                        if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def>", valueText);
                        else sprintf(coloredText, "<col=red>%s%%<col=def>", valueText);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (spaced) sprintf(coloredText, "<col=red>%s %%<col=def>", valueText);
                        else sprintf(coloredText, "<col=red>%s%%<col=def>", valueText);
                        break;
                }
                break;
            case '2': {
                scan++;
                const char* columns[7] = {
                    "", itemBoxRankE, itemBoxRankD, itemBoxRankC, itemBoxRankB, itemBoxRankA, itemBoxRankS
                };
                u8 chance = BdatGetU8Direct(skills, columns[rank], skillId);
                if (spaced) sprintf(coloredText, "<col=red>%d %%<col=def>", chance);
                else sprintf(coloredText, "<col=red>%d%%<col=def>", chance);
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
    return mText.mSkillText;
}

// name-guess: the id of an item, 0 when there is none or its entry is empty.
static inline u32 GetFilledItemId(const CItemData* item) {
    return (item != nullptr && item->mBits != 0) ? item->mWord.mId : 0;
}

CItemBoxInfo::CItemBoxInfo(u8 kind, u16 npcId)
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAcc(nullptr), mTexArcResAcc(nullptr), mpLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mHpValue(nullptr), mHpLabel(nullptr), mMaxHpValue(nullptr), mHpSeparator(nullptr), mStrengthValue(nullptr),
      mStrengthLabel(nullptr), mAgilityValue(nullptr), mAgilityLabel(nullptr), mEtherValue(nullptr), mEtherLabel(nullptr),
      mAttackValue(nullptr), mAttackLabel(nullptr), mDefenseValue(nullptr), mDefenseLabel(nullptr), mEtherDefenseValue(nullptr),
      mEtherDefenseLabel(nullptr), mCritRateValue(nullptr), mCritRateLabel(nullptr), mGuardRateValue(nullptr), mGuardRateLabel(nullptr),
      mActive(0), mState(0), mReady(0), mIdle(1),
      mKind(kind), mNpcId(npcId), mShowItem(0) {
    mPage.Reset();
}

// Reads every slot and does nothing with it; both box classes run it at the end of their constructor.
void CItemBoxPage::Reset() {
    for (int i = 0; i < 12; i++) {
        (void)mSkillIds[i];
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
    u16 itemNo = mKind == KIND_EQUIP ? id : itemOrTarget;
    int kind = (u8)BdatGetItemType(itemNo);
    if (item != nullptr && (item->isDropCrystal() || item->isMadeCrystal())) {
        kind = ITEM_KIND_CRYSTAL;
    }
    switch (kind) {
    case ITEM_KIND_WEAPON:
        ShowWeapon(itemNo, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_GEM:
        ShowGem(itemNo, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG:
        ShowArmour(itemNo, data, (u16)(mKind > KIND_BUY ? (s32)itemOrTarget : -1));
        break;
    case ITEM_KIND_CRYSTAL:
        ShowCrystal(itemNo, data);
        break;
    case ITEM_KIND_COLLECT:
        ShowCollectable(itemNo);
        break;
    case ITEM_KIND_ARTS:
        ShowArtsBook(itemNo);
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

// Place of the picture of a party member.
nw4r::math::VEC3 CItemBoxInfo::GetMemberPos(u8 index) {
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
    BdatHeader* weaponList = ::cf::CfBdat::getItmWpnList();
    BdatGetItemType(itemId);
    u16 id = BdatGetItemId(itemId);
    CItemBoxWeaponRec rec;
    rec.damageLow = BdatGetU16Direct(weaponList, "dmg_low", id);
    rec.damageHigh = BdatGetU16Direct(weaponList, "dmg_hi", id);
    rec.defense = BdatGetU8Direct(weaponList, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(weaponList, "arm_eth", id);
    rec.critRate = BdatGetU8Direct(weaponList, "att_lev", id);
    rec.interval = BdatGetU8Direct(weaponList, "speed", id) / 10.0f;
    rec.guardRate = BdatGetU8Direct(weaponList, "grd_rate", id);
    if (BdatGetU8Direct(weaponList, "flag", id) & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
        u16 level = lookup->getTableLevel();
        rec.damageLow = 1.4f * (f32)(rec.damageLow * level);
        u32 tableLevel = lookup->getTableLevel();
        rec.damageHigh = (s16)(1.5f * (f32)(rec.damageHigh * (u16)tableLevel));
        if (rec.damageLow >= 999) rec.damageLow = 999;
        if (rec.damageHigh >= 999) rec.damageHigh = 999;
    }
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 pcId = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "equip_pc%d", (u8)pcId);
        // Member 11 may use weapon 0x4C although the table does not say so.
        rec.equipable[(u8)i] = BdatGetU8Direct(weaponList, buf, id) != 0;
        if ((u8)pcId == 0xb && id == 0x4c) rec.equipable[(u8)i] = 1;
        if (rec.equipable[(u8)i] == 0) continue;
        rec.interval += getAttackInterval((u8)pcId);
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
        CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[EquipSlots::SLOT_WEAPON]);
        if (item == nullptr || item->mBits == 0) continue;
        u32 oldId = BdatGetItemId(item->mWord.mId);
        u16 oldDamageLow = BdatGetU16Direct(weaponList, "dmg_low", oldId);
        u16 oldDamageHigh = BdatGetU16Direct(weaponList, "dmg_hi", oldId);
        f32 oldInterval = (f32)(BdatGetU8Direct(weaponList, "speed", oldId) / 10.0f);
        f32 oldDamageRate = calcDamageRate((u32)oldDamageLow, (u32)oldDamageHigh, 0, oldInterval);
        u8 oldDefense = BdatGetU8Direct(weaponList, "arm_phy", oldId);
        u8 oldEtherDefense = BdatGetU8Direct(weaponList, "arm_eth", oldId);
        // The original compares the rate before it is set for the new weapon (below).
        if (rec.damageRate > oldDamageRate) rec.damageChange[(u8)i] = 1;
        else if (rec.damageRate < oldDamageRate) rec.damageChange[(u8)i] = 2;
        else rec.damageChange[(u8)i] = 0;
        if (rec.defense > oldDefense) rec.defenseChange[(u8)i] = 1;
        else if (rec.defense < oldDefense) rec.defenseChange[(u8)i] = 2;
        else rec.defenseChange[(u8)i] = 0;
        if (rec.etherDefense > oldEtherDefense) rec.etherDefenseChange[(u8)i] = 1;
        else if (rec.etherDefense < oldEtherDefense) rec.etherDefenseChange[(u8)i] = 2;
        else rec.etherDefenseChange[(u8)i] = 0;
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
    BdatHeader* armourList = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.defense = BdatGetU8Direct(armourList, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(armourList, "arm_eth", id);
    rec.weight = BdatGetU8Direct(armourList, "eva_rate", id);
    u8 armType = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 pcId = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "pc%d", (u8)pcId);
        rec.equipable[(u8)i] = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, buf, id) != 0;
        if (rec.equipable[(u8)i] == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
        cf::CActorParamSkillTable* skills = &member->mSkillTable;
        // Medium and heavy armour also need the member's skill for it.
        if ((u8)armType == ARM_TYPE_HEAVY) {
            if (skills->TestBit(cf::SKILL_WEARS_HEAVY_ARMOUR) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        } else if ((u8)armType == ARM_TYPE_MEDIUM) {
            if (skills->TestBit(cf::SKILL_WEARS_MEDIUM_ARMOUR) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        }
        s16 itemIndex = -1;
        switch ((u16)type) {
            case ITEM_KIND_HEAD: itemIndex = member->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = member->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = member->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = member->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = member->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        if (itemIndex < 0) continue;
        CItemData* equipped = CItemBlock::getKindItem((u16)type, itemIndex);
        if (equipped == nullptr || equipped->mBits == 0) continue;
        u32 oldId = BdatGetItemId(equipped->mWord.mId);
        u8 oldDefense = BdatGetU8Direct(armourList, "arm_phy", oldId);
        u8 oldEtherDefense = BdatGetU8Direct(armourList, "arm_eth", oldId);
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
    u16 skillId;
    u32 spaced;
    CItemData* item = data != nullptr ? data : nullptr;
    BdatHeader* skillList = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == nullptr) {
        BdatGetItemType(itemId);
    }
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        skillId = inst->getSkillId(item);
    } else {
        skillId = BdatGetItemId(itemId);
    }
    u32 rank;
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        rank = (u16)inst->getRank(item);
    } else {
        rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxGemRec rec;
    rec.rank = (u8)rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    char* noValueText = BdatGetStrByTableKey("MNU_shop", "name", 0xf);
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", noValueText);
    }
    rec.valueType = BdatGetU8Direct(skillList, "rvs_type", (u16)skillId);
    rec.element = BdatGetU8Direct(skillList, "atr_type", (u16)skillId);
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
            BdatGetStrDirect(skillList, "rvs_caption", (u16)skillId));
    spaced = 1;
    if (CDeviceSC::getLanguage() != SC_LANG_FR) {
        if (CDeviceSC::getLanguage() != SC_LANG_DE) {
            spaced = 0;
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
                        if (spaced) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (spaced) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                // The other way round than in GetSkillText, so the chance is that of another rank. Nobody shows this text.
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 chance = BdatGetU8Direct(skillList, labels[rec.rank], (u16)skillId);
                if (spaced) sprintf(tagText, "<col=red>%d %%<col=def>", chance);
                else sprintf(tagText, "<col=red>%d%%<col=def>", chance);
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
    u16 id = BdatGetItemId(item);
    CItemBoxCollectRec r;
    r.type = BdatGetU8Direct(tbl, "type", id);
    r.typeName = BdatGetStrByTableKey("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", id);
    if (r.mapId == 0x1A) {
        r.mapName = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxArtsBookRec CItemBoxInfo::BuildArtsBookRec(u16 item) {
    BdatHeader* artsBookList = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    CItemBoxArtsBookRec rec;
    rec.category = BdatGetU8Direct(artsBookList, "memory_type", id);
    u8 pcId = BdatGetU8Direct(artsBookList, "pc_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 memberId = getPartyPcId(i);
        rec.selected[(u8)i] = memberId == (u8)pcId;
    }
    u8 artsId = BdatGetU8Direct(artsBookList, "get_arts", id);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", (u8)artsId);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
    u8 weaponType = (u8)lookup->getWeaponType();
    rec.learned = false;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[weaponType].arts[artsIndex];
    switch (rec.category) {
        case CItemBoxArtsBookRec::BOOK_LEARN: if (entry->mLevel != 0) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT: if ((entry->mFlags >> 7) & 1) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH: if ((entry->mFlags >> 6) & 1) rec.learned = true; break;
    }
    return rec;
}
CItemBoxCrystalRec1 CItemBoxInfo::BuildCrystalRec(u16 item, CItemData* data) {
    CItemData* crystal;
    if (data != nullptr)
        crystal = data;
    else
        crystal = nullptr;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = crystal->getImpl()->getRank(crystal);
    CItemBoxCrystalRec1 rec;
    rec.rank = rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 skillId = (u16)crystal->getImpl()->getSlotSkillId(crystal, (u8)i);
        if ((s32)skillId > 0) {
            rec.names[rec.count] =
                BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
            rec.values[rec.count] = crystal->getImpl()->getSlotSkillValue(crystal, (u8)i);
            rec.skillIds[rec.count] = skillId;
            rec.count++;
        }
    }
    return rec;
}
// Values of a weapon and the members that can use it.
void CItemBoxInfo::ShowWeapon(u16 itemId, CItemData* data, u32 equipTarget) {
    ClearWeapon();
    CItemBoxWeaponRec weapon = BuildWeaponRec(itemId);
    ml::FixStr<32> text;
    text.format("%d%s%d", weapon.damageLow, BdatGetStrByTableKey("MNU_item", "name", 0xb), weapon.damageHigh);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", text.mString, nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", weapon.defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", weapon.etherDefense);
    char* critPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* critSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (weapon.critRate != 0) {
        text.format("%s%d%s", critPrefix, weapon.critRate, critSuffix);
    } else {
        text.format("%d%s", weapon.critRate, critSuffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", text.mString, nullptr);
    char* guardPrefix = BdatGetStrByTableKey("MNU_item", "name", 0x7f);
    char* guardSuffix = BdatGetStrByTableKey("MNU_item", "name", 0x80);
    if (weapon.guardRate != 0) {
        text.format("%s%d%s", guardPrefix, weapon.guardRate, guardSuffix);
    } else {
        text.format("%d%s", weapon.guardRate, guardSuffix);
    }
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", text.mString, nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value22", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para25", "", nullptr);
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 canEquip = weapon.equipable[(u8)i];
        u32 color = canEquip != 0 ? 0xFFFFFFFF : 0x777777FF;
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
            canEquip ? mHighlightBlack : dimA,
            canEquip ? mHighlightWhite : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (canEquip != 0 && data != nullptr) {
            u8 pcId = (u8)getPartyPcId((u8)i);
            if (pcId != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
                CItemData* equipped = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[EquipSlots::SLOT_WEAPON]);
                if (equipped != nullptr && equipped->mBits != 0 && data == equipped) {
                    char markName[0x20];
                    sprintf(markName, "pic_eq%02d", (u8)i + 1);
                    u8 shownPcId = getPartyPcId((equipTarget >> 8) & 0xFF);
                    TPLPalette* tex;
                    if ((s32)pcId == (s32)shownPcId) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                    } else {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                    }
                    if (tex == nullptr) {
                        tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                    }
                    if (tex != nullptr) {
                        PaneSetTexPaletteByName(mpLayout, markName, tex);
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
    CItemBoxArmourRec armour = BuildArmourRec(itemId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value02", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value04", "", nullptr);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_value07", "", nullptr);
    setLayoutTextBoxNumber(mpLayout, "txt_value08", armour.defense);
    setLayoutTextBoxNumber(mpLayout, "txt_value09", armour.etherDefense);
    setLayoutTextBoxNumber(mpLayout, "txt_value22", armour.weight);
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
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_captionBlack, &itemBoxInfo_captionWhite);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 canEquip = armour.equipable[(u8)i];
        u32 color = canEquip != 0 ? 0xFFFFFFFF : 0x777777FF;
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
            canEquip ? mHighlightBlack : dimA,
            canEquip ? mHighlightWhite : dimB,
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
        if (canEquip == 0 || record == nullptr) continue;
        int pcId = getPartyPcId(i);
        if (pcId == 0) continue;
        cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcId);
        u16 kind = BdatGetItemType(itemId);
        s16 itemIndex = -1;
        switch (kind) {
            case ITEM_KIND_HEAD: itemIndex = lookup->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = lookup->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = lookup->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = lookup->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = lookup->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        CItemData* equipped = CItemBlock::getKindItem((u16)kind, itemIndex);
        if (equipped == nullptr || equipped->mBits == 0 || record != equipped) continue;
        char buf2[0x20];
        sprintf(buf2, "pic_eq%02d", (u8)i + 1);
        int shownPcId = getPartyPcId((equipTarget >> 8) & 0xFF);
        TPLPalette* tex;
        if (pcId == (u8)shownPcId) {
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
        u8 rank;
        u32 idx;
        u16 slotNum = (u16)record->getImpl()->getSlotNum(record);
        u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
        for (u32 i = 0; i < 3; i++) {
            idx = (u8)i + 1;
            char buf[0x20];
            sprintf(buf, "pic_ethcol%02d", idx);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
            if ((u8)i < slotNum) {
                pane->SetVisible(true);
                s16 value;
                TPLPalette* tex;
                u16 skillId = 0;
                rank = 0;
                value = 0;
                tex = nullptr;
                s16 gemIndex = (s16)record->getImpl()->getSlotGemId(record, (u8)i);
                if (gemIndex != -1) {
                    CItemData* rec = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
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
                    u16 nameRow = rec->getImpl()->getSkillId(rec);
                    char* skillName = BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", nameRow);
                    text.format("%s%s", skillName, rec2.rankName);
                    skillId = rec->getImpl()->getSkillId(rec);
                    rank = (rec)->getRank();
                    value = (s16)rec->getImpl()->getSkillValue(rec);
                } else {
                    CItemRec* sub = record->getImpl()->getSlotGem(record, (u8)i);
                    if (sub != nullptr && sub->mSlot.mEnabled != 0) {
                        char* rankName;
                        skillId = sub->mSlot.mId;
                        BdatHeader* skillBdat = ::cf::CfBdat::spBtlSkillListFileData;
                        rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - (sub->mWord.mRank - 1));
                        u8 element = BdatGetU8Direct(skillBdat, "atr_type", skillId);
                        switch (element) {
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
                            u8 valueType = BdatGetU8Direct(skillBdat, "rvs_type", skillId);
                            if (valueType != CItemBoxGemRec::VALUE_NONE) {
                                if (valueType >= CItemBoxGemRec::VALUE_PERCENT && valueType <= CItemBoxGemRec::VALUE_PERCENT_2) {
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
                        char* s = BdatGetStrDirect(skillBdat, "name", skillId);
                        text.format("%s%s", s, rankName);
                        rank = (u8)sub->mWord.mRank;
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
                    mPage.SetSkillId((u8)i, skillId);
                    mPage.SetKind((u8)i, ITEM_KIND_GEM);
                    mPage.SetRank((u8)i, rank);
                    if ((u8)i < 12) mPage.mValues[(u8)i] = value;
                    mPage.SetPos((u8)i, pos);
                }
            } else {
                pane->SetVisible(false);
            }
        }
    } else {
        BdatHeader* table = LookupItemTypeTable(itemId);
        u16 id = BdatGetItemId(itemId);
        int slotNum = (u8)BdatGetU8Direct(table, "jwl_slot", id);
        u32 tag = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
        for (u32 i = 0; i < 3; i++) {
            nw4r::lyt::Pane* pane;
            u16 skillId;
            u8 rank;
            u32 idx = (u8)i + 1;
            char buf2[0x20];
            sprintf(buf2, "pic_ethcol%02d", idx);
            pane = mpLayout->GetRootPane()->FindPaneByName(buf2, true);
            skillId = 0;
            rank = 0;
            u8 percent = 0;
            if ((int)(u8)i < slotNum) {
                pane->SetVisible(true);
                TPLPalette* tex = nullptr;
                text.format("jwl_skill%d", idx);
                u16 gemItemId = BdatGetU16Direct(table, text.c_str(), id);
                if (gemItemId != 0) {
                    CItemBoxGemRec rec3 = BuildGemRec(gemItemId, nullptr);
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
                    char* s = BuildItemNameStr(gemItemId);
                    text.format("%s%s", s, rec3.rankName);
                    skillId = BdatGetItemId(gemItemId);
                    rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", gemItemId);
                    percent = (u8)BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemItemId);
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
                    mPage.SetSkillId((u8)i, (s16)skillId);
                    mPage.SetKind((u8)i, ITEM_KIND_GEM);
                    mPage.SetRank((u8)i, (u8)rank);
                    if ((u8)i < 12) mPage.mValues[(u8)i] = (s16)percent;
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
    CItemBoxArtsBookRec book = BuildArtsBookRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (book.learned) row = 0x2b;
    char* label = BdatGetStrByTableKey(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, nullptr);
    u32 color;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = book.selected[(u8)i];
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
    if ((s8)rec.value[0] == '0') {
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
        mPage.SetSkillId(0, id);
        mPage.SetKind(0, (data != nullptr) ? ITEM_KIND_GEM : ITEM_KIND_CRYSTAL);
        mPage.SetRank(0, (data != nullptr)
            ? item->getRank()
            : 0);
        mPage.SetValue(0, (data != nullptr)
            ? item->getImpl()->getSkillValue(item)
            : 0);
        mPage.SetPos(0, pos);
    }

    u16 skillId;
    if (data != nullptr) {
        skillId = item->getImpl()->getSkillId(item);
    } else {
        skillId = BdatGetItemId(itemId);
    }
    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)skillId);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para52",
                             BdatGetStrByTableKey("MNU_item", "name", (u8)attach + 0x15), nullptr);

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
        int pcId = getPartyPcId(i);
        if (pcId == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
        // What the member wears, weapon first.
        u8 kinds[6] = {
            ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
        };
        s16 ids[6] = {
            member->equip.items[EquipSlots::SLOT_WEAPON], member->equip.items[EquipSlots::SLOT_HEAD],
            member->equip.items[EquipSlots::SLOT_BODY], member->equip.items[EquipSlots::SLOT_ARM],
            member->equip.items[EquipSlots::SLOT_WAIST], member->equip.items[EquipSlots::SLOT_LEGG]
        };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* equipped = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (equipped == nullptr || equipped->mBits == 0) continue;
            u8 cnt = equipped->getImpl()->getSlotNum(equipped);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int gemIndex =
                    equipped->getImpl()->getSlotGemId(equipped, (u8)k);
                CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                if (gem == nullptr || gem->mBits == 0 || data != gem) continue;
                caption.format("pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (pcId == getPartyPcId((equipTarget >> 8) & 0xFF)) {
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
    u8 kind = ITEM_KIND_CRYSTAL;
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
            mPage.SetSkillId(i, cur.skillIds[i]);
            mPage.SetKind(i, kind);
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
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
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
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para23", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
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
            char paneName[0x20];
            sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
            nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
            pane->SetVisible(false);
        } else {
            u8 pcId = (u8)getPartyPcId((u8)i);
            u32 resType = nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE;
            u32 nameId = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlPcListFileData, "tag_icon", pcId);
            char* tplName = MakeTplNameSysFile(nameId);
            TPLPalette* icon = static_cast<TPLPalette*>(CUICfManager::getArcResourceAccessor()->GetResource(resType, tplName, nullptr));
            if (icon != nullptr) {
                idx = (u32)((u8)i + 1);
                char buf[0x20];
                sprintf(buf, "pic_pc%02d", idx);
                nw4r::lyt::Pane* iconPane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                PaneSetTexPalette(iconPane, icon);
                PaneSetVtxColorAll(iconPane, 0x777777ffu);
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
                GXColorS10 colors[2] = {blackColor, whiteColor};
                sprintf(buf, "pic_pcbs%02d", idx);
                nw4r::lyt::Pane* highlightPane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
                nw4r::lyt::Material* material = highlightPane->GetMaterial();
                for (u32 j = 0; j < 2; j++) {
                    material->SetTevColor((u8)j, colors[(u8)j]);
                }
            }
        }
    }
}

// Tints a stat row by the sign of the change: red for worse, blue for better.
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
    u8 partyIndex = (u8)((equipTarget >> 8) & 0xFF);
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

    // ---- the member ----
    u8 memberId = getPartyPcId(partyIndex);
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

    cf::CActorStats* totalStats = stats->getTotalStats();
    cf::CActorStats* tableStats = stats->getTableStats();
    cf::CActorStatRates* rateBonus = stats->getRateBonusSum();
    charObj->equip.getStats(EquipSlots::SLOT_WEAPON);

    // ---- weight of the armour, less what a skill takes off ----
    s32 weightSum = (s32)SumArmorWeight(member, 0);
    u32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
    if (weightReduction != 0) {
        weightSum = weightSum - (s32)weightReduction;
        if (weightSum < 0) weightSum = 0;
    }

    // ---- the values as they are now ----
    s16 ether = (0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)(totalStats->eth + GetGemEffect(member, GEM_SKILL_ETHER, nullptr))));
    s16 strength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
    s16 etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, nullptr))));
    s16 agility = (0.01f * ((100.0f + (f32)rateBonus->agi) * (f32)(totalStats->agi + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr) - weightSum)));
    s16 defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, nullptr))));
    s16 critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, nullptr))));
    s16 hpStat = (totalStats->maxHp + (f32)RoundHalfAway0(
        0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + GetGemEffect(member, GEM_SKILL_MAX_HP, nullptr)))));
    if (hpStat > 9999) hpStat = 9999;

    // With SKILL_NO_GEMS the bars are worked out again: it raises them while no gem is worn.
    if (HasNoGem(member, nullptr)) {
        s32 equipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
        if (equipBonus != 0) {
            ether = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)equipBonus) * (f32)(totalStats->eth + GetGemEffect(member, GEM_SKILL_ETHER, nullptr))));
            strength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)equipBonus) * (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
            agility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)equipBonus) *
                (f32)(totalStats->agi + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr) - weightSum)));
            hpStat = (totalStats->maxHp + (f32)RoundHalfAway0(
                0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + (equipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, nullptr))))));
            if (hpStat > 9999) hpStat = 9999;
        }
    }

    // ---- damage with the weapon in use ----
    CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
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

    // ---- all in the normal colours ----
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

    // ---- the values with the new item, coloured by the change ----
    if (newItem != nullptr && canEquip != 0) {
        if (slot == 0) {
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);

            // ether
            s16 strengthDelta = 0;
            {
                s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                    GetGemEffect(member, GEM_SKILL_ETHER, nullptr))));
                s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) *
                    (f32)(totalStats->eth + GetGemEffect(member, GEM_SKILL_ETHER, newItem))));
                s16 etherDelta = (s16)(newEther - oldEther);
                LayoutSetTextBoxInt(mEtherValue, newEther);
                ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);
            }

            // strength
            {
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                    GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, newItem))));
                strengthDelta = (s16)(newStrength - oldStrength);
                LayoutSetTextBoxInt(mStrengthValue, newStrength);
                ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);
            }

            s16 agilityBase = totalStats->agi;
            s32 weightSum = (s32)SumArmorWeight(member, 0);
            u32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                weightSum -= (s32)weightReduction;
                if (weightSum < 0) weightSum = 0;
            }

            // agility
            {
                agilityBase -= (s16)weightSum;
                if (agilityBase <= 0) agilityBase = 1;
                s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                    (f32)(agilityBase + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr))));
                s16 newAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)newEquipBonus) *
                    (f32)(agilityBase + GetGemEffect(member, GEM_SKILL_AGILITY, newItem))));
                s16 agilityDelta = (s16)(newAgility - oldAgility);
                LayoutSetTextBoxInt(mAgilityValue, newAgility);
                ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
            }

            // maximum HP
            {
                s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                    (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, nullptr))))));
                s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                    (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, newItem))))));
                if (oldMaxHp > 9999) oldMaxHp = 9999;
                if (newMaxHp > 9999) newMaxHp = 9999;
                s16 maxHpDelta = (s16)(newMaxHp - oldMaxHp);
                if (stats->getHp() > (f32)newMaxHp) {
                    LayoutSetTextBoxInt(mHpValue, newMaxHp);
                }
                LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
                ITEMBOX_DELTA_COLOR3(mHpValue, mMaxHpValue, mHpSeparator, mHpLabel, maxHpDelta);
            }
            s16 itemIndex = 0;
            switch (type) {
            case ITEM_KIND_WEAPON: itemIndex = charObj->equip.items[EquipSlots::SLOT_WEAPON]; break;
            case ITEM_KIND_HEAD: itemIndex = charObj->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = charObj->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = charObj->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = charObj->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = charObj->equip.items[EquipSlots::SLOT_LEGG]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, itemIndex);
            if (type == ITEM_KIND_WEAPON) {
                CItemBoxWeaponRec oldWeapon = BuildWeaponRec(GetFilledItemId(item));
                CItemBoxWeaponRec newWeapon = BuildWeaponRec(newItem->mWord.mId);
                s32 oldEquipBonus = 0;
                s32 newEquipBonus = 0;
                if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
                if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                    GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, newItem))));
                // oldAttackLow is not used, but retail works it out.
                s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)oldWeapon.damageLow, nullptr);
                s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)oldWeapon.damageHigh, nullptr);
                s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)newWeapon.damageLow, newItem);
                s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)newWeapon.damageHigh, newItem);
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                s32 attackDelta = newAttackHigh - oldAttackHigh;
                newWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                    (f32)((totalStats->armEth - oldWeapon.etherDefense) + newWeapon.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, newItem))));
                oldWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member,
                    GEM_SKILL_ETHER_DEFENSE, nullptr))));
                newWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                    (f32)((totalStats->armPhy - oldWeapon.defense) + newWeapon.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, newItem))));
                oldWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, nullptr))));
                newWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                    (f32)((totalStats->critRate - oldWeapon.critRate) + newWeapon.critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, newItem))));
                oldWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member,
                    GEM_SKILL_CRIT_RATE, nullptr))));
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
                if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
                if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
                // Skills raise the defences of armour by its type.
                u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
                switch (oldArmorType) {
                    case ARM_TYPE_HEAVY: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                            oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                        }
                        s32 etherBonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                        if (etherBonus != 0) {
                            oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)etherBonus);
                        }
                        break;
                    }
                    case ARM_TYPE_MEDIUM: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                            oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                        }
                        break;
                    }
                    case ARM_TYPE_LIGHT: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                            oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                        }
                        break;
                    }
                }
                u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
                switch (newArmorType) {
                    case ARM_TYPE_HEAVY: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                            newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                        }
                        s32 etherBonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                        if (etherBonus != 0) {
                            newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)etherBonus);
                        }
                        break;
                    }
                    case ARM_TYPE_MEDIUM: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                            newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                        }
                        break;
                    }
                    case ARM_TYPE_LIGHT: {
                        s32 bonus = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                        if (bonus != 0) {
                            f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                            newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                            newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                        }
                        break;
                    }
                }
                // weight
                s32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
                if (weightReduction != 0) {
                    oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                    newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                    if (oldArmor.weight < 0) oldArmor.weight = 0;
                    if (newArmor.weight < 0) newArmor.weight = 0;
                }
                s16 slotSum = (s16)(charObj->equip.items[EquipSlots::SLOT_HEAD] +
                                      charObj->equip.items[EquipSlots::SLOT_BODY] +
                                      charObj->equip.items[EquipSlots::SLOT_ARM] +
                                      charObj->equip.items[EquipSlots::SLOT_WAIST] +
                                      charObj->equip.items[EquipSlots::SLOT_LEGG]);
                if (slotSum <= -5) {
                    GetSkillBonus(member, cf::SKILL_UNARMOURED_EVASION);
                }
                newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                    (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, newItem))));
                oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, nullptr))));
                newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                    (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, newItem))));
                oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, nullptr))));
                s16 defenseDelta;
                s16 etherDefenseDelta;
                s16 critRateDelta = 0;
                s16 agilityDelta;
                // the values that need the weapon in use
                CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
                if (weapon != nullptr && weapon->mBits != 0) {
                    BuildWeaponRec(weapon->mWord.mId);
                    s16 newCritRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                        (f32)(totalStats->critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, newItem))));
                    s16 oldCritRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                        (f32)(totalStats->critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, nullptr))));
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
                     (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr))));
                s16 newAgility = (0.01f *
                    ((100.0f + (f32)newEquipBonus) *
                     (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member, GEM_SKILL_AGILITY, newItem))));
                if (oldAgility <= 0) oldAgility = 1;
                if (newAgility <= 0) newAgility = 1;
                agilityDelta = (s16)(newAgility - oldAgility);
                s32 attackDelta = 0;
                if (weapon != nullptr && weapon->mBits != 0) {
                    CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                    s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                        (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
                    s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                        (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, newItem))));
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
                ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
                ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
                ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
                ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);
                ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
            }
        } else {
            // A gem: the values with it in the slot.
            s32 currentEquipBonus = 0;
            if (HasNoGem(member, nullptr)) {
                currentEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            }
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)currentEquipBonus) *
                (f32)((totalStats->eth) + (GetGemEffect(member, GEM_SKILL_ETHER, nullptr)))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)((totalStats->eth) + (SumGemBonus(member, GEM_SKILL_ETHER, newItem, slot)))));
            s16 etherDelta = (s16)(newEther - oldEther);
            LayoutSetTextBoxInt(mEtherValue, newEther);
            ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);

            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)currentEquipBonus) *
                (f32)((totalStats->str) + (GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr)))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)((totalStats->str) + (SumGemBonus(member, GEM_SKILL_STRENGTH, newItem,
                slot)))));
            s16 strengthDelta = (s16)(newStrength - oldStrength);
            LayoutSetTextBoxInt(mStrengthValue, newStrength);
            ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);

            s16 oldHp = (totalStats->maxHp + (f32)RoundHalfAway0(
                0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp + (currentEquipBonus +
                    GetGemEffect(member, GEM_SKILL_MAX_HP, nullptr))))));
            s16 newHp = (totalStats->maxHp + (f32)RoundHalfAway0(
                0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp +
                    SumGemBonus(member, GEM_SKILL_MAX_HP, newItem, slot)))));
            if (oldHp > 9999) oldHp = 9999;
            if (newHp > 9999) newHp = 9999;
            s16 hpDelta = (s16)(newHp - oldHp);
            if (stats->getHp() > (f32)newHp) {
                LayoutSetTextBoxInt(mHpValue, newHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newHp);
            ITEMBOX_DELTA_COLOR3(mHpValue, mMaxHpValue, mHpSeparator, mHpLabel, hpDelta);

            s16 oldEtherDefense = (0.01f * ((100.0f + (f32)(rateBonus->armEth)) * (f32)((totalStats->armEth) + (GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE,
                nullptr)))));
            s16 newEtherDefense = (0.01f * ((100.0f + (f32)(rateBonus->armEth)) *
                (f32)((totalStats->armEth) + (SumGemBonus(member, GEM_SKILL_ETHER_DEFENSE, newItem, slot)))));
            s16 etherDefenseDelta = (s16)(newEtherDefense - oldEtherDefense);
            LayoutSetTextBoxInt(mEtherDefenseValue, newEtherDefense);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);

            s16 agilityBase = totalStats->agi;
            s32 weightSum = (s32)SumArmorWeight(member, 0);
            s32 weightReduction = (s32)GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                weightSum -= weightReduction;
                if (weightSum < 0) weightSum = 0;
            }
            agilityBase -= (s16)weightSum;
            if (agilityBase <= 0) agilityBase = 1;
            s16 oldAgility = (0.01f *
                ((100.0f + (f32)rateBonus->agi + (f32)currentEquipBonus) *
                 (f32)(agilityBase + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr))));

            s16 newAgility = (0.01f * ((100.0f + (f32)(rateBonus->agi)) * (f32)((agilityBase) + (SumGemBonus(member, GEM_SKILL_AGILITY, newItem, slot)))));
            s16 agilityDelta = (s16)(newAgility - oldAgility);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);

            s16 oldDefense = (0.01f * ((100.0f + (f32)(rateBonus->armPhy)) * (f32)((totalStats->armPhy) + (GetGemEffect(member, GEM_SKILL_DEFENSE, nullptr)))));
            s16 newDefense = (0.01f * ((100.0f + (f32)(rateBonus->armPhy)) * (f32)((totalStats->armPhy) + (SumGemBonus(member, GEM_SKILL_DEFENSE,
                newItem, slot)))));
            s16 defenseDelta = (s16)(newDefense - oldDefense);
            LayoutSetTextBoxInt(mDefenseValue, newDefense);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);

            s16 oldCritRate = (0.01f * ((100.0f + (f32)(rateBonus->critRate)) * (f32)((totalStats->critRate) + (GetGemEffect(member, GEM_SKILL_CRIT_RATE,
                nullptr)))));
            s16 newCritRate = (0.01f * ((100.0f + (f32)(rateBonus->critRate)) *
                (f32)((totalStats->critRate) + (SumGemBonus(member, GEM_SKILL_CRIT_RATE, newItem, slot)))));
            s16 critRateDelta = (s16)(newCritRate - oldCritRate);
            textBuffer.format("%d%s", newCritRate, BdatGetStrByTableKey("MNU_item", "name", 0x80));
            SetLayoutSelfText(mCritRateValue, textBuffer.mString, nullptr);
            ITEMBOX_DELTA_COLOR(mCritRateValue, mCritRateLabel, critRateDelta);

            s32 attackDelta = 0;
            CItemData* currentWeaponItem = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
            if (currentWeaponItem != nullptr && currentWeaponItem->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(currentWeaponItem->mWord.mId);
                s16 oldAttackBase = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)currentEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
                s16 newAttackBase = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + SumGemBonus(member, GEM_SKILL_STRENGTH,
                    newItem, slot))));

                // The result is not used: the comparison starts from the upper bound.
                CalcDamageLow(member, (u16)weaponStats.damageLow, nullptr);
                u16 oldAttackHigh = oldAttackBase + CalcDamageHigh(member, (u16)weaponStats.damageHigh, nullptr);
                u16 newAttackLow = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.damageLow *
                    (SumGemBonus(member, GEM_SKILL_DAMAGE_LOW, newItem, slot) + GetSkillBonus(member, cf::SKILL_WEAPON_DAMAGE_UP) + 100)));
                u16 newAttackHigh = newAttackBase + (s32)(0.01f * (f32)((u16)weaponStats.damageHigh *
                    (SumGemBonus(member, GEM_SKILL_DAMAGE_HIGH, newItem, slot) + GetSkillBonus(member, cf::SKILL_WEAPON_DAMAGE_UP) + 100)));
                if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
                attackDelta = newAttackHigh - oldAttackHigh;

                textBuffer.format("%d%s%d", newAttackLow, BdatGetStrByTableKey("MNU_item", "name", 0xB), newAttackHigh);
                SetLayoutSelfText(mAttackValue,
                              textBuffer.mString, nullptr);
            }
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
        }

    } else if (newItem != nullptr && canEquip == 0) {
        // The member cannot equip it: the values are grey.
        if (slot == 0 && type != ITEM_KIND_WEAPON && CanWearArmour(member, newItem)) {
            s16 itemIndex = 0;
            switch (type) {
            case ITEM_KIND_WEAPON: itemIndex = charObj->equip.items[EquipSlots::SLOT_WEAPON]; break;
            case ITEM_KIND_HEAD: itemIndex = charObj->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = charObj->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = charObj->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = charObj->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = charObj->equip.items[EquipSlots::SLOT_LEGG]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, itemIndex);
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(newItem->mWord.mId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, newItem->mWord.mId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, nullptr)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            if (HasNoGem(member, newItem)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            // The three values without the new item (oldEther, oldStrength, oldMaxHp) are not used, but retail works them out.
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, GEM_SKILL_ETHER, nullptr))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) *
                (f32)(totalStats->eth + GetGemEffect(member, GEM_SKILL_ETHER, newItem))));
            LayoutSetTextBoxInt(mEtherValue, (s16)newEther);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, newItem))));
            LayoutSetTextBoxInt(mStrengthValue, (s16)newStrength);
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, nullptr))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, newItem))))));
            if (newMaxHp > 9999) newMaxHp = 9999;
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            // Skills raise the defences of armour by its type.
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            switch (oldArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    s32 etherBonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (etherBonus != 0) {
                        oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)etherBonus);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            u8 newArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(newItem->mWord.mId));
            switch (newArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    s32 etherBonus = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (etherBonus != 0) {
                        newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)etherBonus);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 bonus = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                    if (bonus != 0) {
                        f32 scale = 100.0f + (f32)bonus; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            // weight
            s32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[EquipSlots::SLOT_HEAD] +
                                  charObj->equip.items[EquipSlots::SLOT_BODY] +
                                  charObj->equip.items[EquipSlots::SLOT_ARM] +
                                  charObj->equip.items[EquipSlots::SLOT_WAIST] +
                                  charObj->equip.items[EquipSlots::SLOT_LEGG]);
            if (slotSum <= -5) {
                GetSkillBonus(member, cf::SKILL_UNARMOURED_EVASION);
            }
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, newItem))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, nullptr))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, newItem))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, nullptr))));
            // oldAgility is not used, but retail works it out.
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, GEM_SKILL_AGILITY, nullptr))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                GEM_SKILL_AGILITY, newItem))));
            if (newAgility <= 0) newAgility = 1;
            // the values that need the weapon in use
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, nullptr))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, newItem))));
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
            // all greyed
            GXColorS10 labelBlack = itemBoxInfo_captionOffBlack;
            GXColorS10 labelWhite = itemBoxInfo_captionOffWhite;
            GXColorS10 valueBlack = itemBoxInfo_itemValueOffBlack;
            GXColorS10 valueWhite = itemBoxInfo_itemValueOffWhite;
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
        // Nothing to compare: no values.
        GXColorS10 labelBlack = itemBoxInfo_captionOffBlack;
        GXColorS10 labelWhite = itemBoxInfo_captionOffWhite;
        GXColorS10 valueBlack = itemBoxInfo_itemValueOffBlack;
        GXColorS10 valueWhite = itemBoxInfo_itemValueOffWhite;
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

    // ---- the skills of the eight gem slots, now and with the new item ----
    CItemBoxInfoEntry oldGems[8];
    u8 oldGemNum = 0;
    CItemBoxInfoEntry newGems[8];
    u8 newGemNum = 0;

    // weapon slot
    {
        s16 weaponId = charObj->equip.items[EquipSlots::SLOT_WEAPON];
        s16 headId = charObj->equip.items[EquipSlots::SLOT_HEAD];
        s16 bodyId = charObj->equip.items[EquipSlots::SLOT_BODY];
        s16 armId = charObj->equip.items[EquipSlots::SLOT_ARM];
        s16 waistId = charObj->equip.items[EquipSlots::SLOT_WAIST];
        s16 leggId = charObj->equip.items[EquipSlots::SLOT_LEGG];
        CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weaponId);
        CItemData* items[5];
        items[0] = CItemBlock::getKindItem(ITEM_KIND_HEAD, headId);
        items[1] = CItemBlock::getKindItem(ITEM_KIND_BODY, bodyId);
        items[2] = CItemBlock::getKindItem(ITEM_KIND_ARM, armId);
        items[3] = CItemBlock::getKindItem(ITEM_KIND_WAIST, waistId);
        items[4] = CItemBlock::getKindItem(ITEM_KIND_LEGG, leggId);
        if (weapon != nullptr) {
            CItemImpl* itemImpl = weapon->getImpl();
            u8 cnt = itemImpl->getSlotNum(weapon);
            for (u8 i = 0; i < 3; i++) {
                CItemBoxInfoEntry slotEntry;
                if (i < cnt) {
                    CItemImpl* recordImpl = weapon->getImpl();
                    CItemRec* e = recordImpl->getSlotGem(weapon, i);
                    if (e != nullptr) {
                        slotEntry = CItemBoxInfoEntry(e->mSlot.mId,
                                                (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                oldGems[oldGemNum++] = slotEntry;
                if (type != ITEM_KIND_WEAPON || newItem == nullptr) {
                    newGems[newGemNum++] = slotEntry;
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
                        newGems[newGemNum++] = slotEntry;
                    }
                } else {
                    newGems[newGemNum++] = CItemBoxInfoEntry();
                    newGems[newGemNum++] = CItemBoxInfoEntry();
                    newGems[newGemNum++] = CItemBoxInfoEntry();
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
                    newGems[newGemNum++] = slotEntry;
                }
            } else {
                newGems[newGemNum++] = CItemBoxInfoEntry();
                newGems[newGemNum++] = CItemBoxInfoEntry();
                newGems[newGemNum++] = CItemBoxInfoEntry();
            }
            } else {
                newGems[newGemNum++] = CItemBoxInfoEntry();
                newGems[newGemNum++] = CItemBoxInfoEntry();
                newGems[newGemNum++] = CItemBoxInfoEntry();
            }
        }
        // armor slots
        {
            u8 slotKinds[5] = { ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG };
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
                oldGems[oldGemNum++] = slotEntry;
                if (type != slotKinds[i] || newItem == nullptr) {
                    newGems[newGemNum++] = slotEntry;
                }
                if (type == slotKinds[i] && newItem != nullptr) {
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
                    newGems[newGemNum++] = added;
                }
            }
        }

        // A gem takes the place of the one in the selected slot.
        if (type == ITEM_KIND_GEM) {
            CItemBoxInfoEntry candidate;
            CItemData* replacement = newItem != nullptr ? newItem : nullptr;
            if (replacement != nullptr && canEquip != 0) {
                u16 skillId;
                s16 gemValue;
                u8 gemSlot = 0;
                u32 equippedKinds[6] = {
                    ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
                };
                s16 equippedIndices[6] = {
                    charObj->equip.items[EquipSlots::SLOT_WEAPON], charObj->equip.items[EquipSlots::SLOT_HEAD],
                    charObj->equip.items[EquipSlots::SLOT_BODY], charObj->equip.items[EquipSlots::SLOT_ARM],
                    charObj->equip.items[EquipSlots::SLOT_WAIST], charObj->equip.items[EquipSlots::SLOT_LEGG]
                };
                for (u8 equipIndex = 0; equipIndex < 6; equipIndex++) {
                    CItemData* equipped = CItemBlock::getKindItem(
                                                    (u8)equippedKinds[equipIndex],
                                                    equippedIndices[equipIndex]);
                    if (equipped != nullptr && equipped->mBits != 0) {
                        CItemImpl* countImpl = equipped->getImpl();
                        u16 count = (u16)countImpl->getSlotNum(equipped);
                        for (u8 gemNum = 0; gemNum < count; gemNum++) {
                            CItemImpl* indexImpl = equipped->getImpl();
                            s16 gemIndex = (s16)indexImpl->getSlotGemId(equipped, gemNum);
                            if (gemIndex != -1) {
                                CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                                if (gem != nullptr && gem->mBits != 0 &&
                                    gem == replacement) {
                                    if (equipIndex == 0) {
                                        gemSlot = gemNum + 1;
                                    } else {
                                        gemSlot = equipIndex + 3;
                                    }
                                    break;
                                }
                            } else if (replacement == nullptr) {
                                CItemImpl* recordImpl = equipped->getImpl();
                                CItemRec* record = recordImpl->getSlotGem(equipped, gemNum);
                                if (record == nullptr || record->mSlot.mEnabled == 0) continue;

                                skillId = record->mSlot.mId;
                                u16 newSkillId = replacement->getSkillId();
                                gemValue = record->mWord.mValue;
                                u32 candidateValue = replacement->getSkillValue();
                                int idDiff = newSkillId - skillId;
                                int valueDiff = candidateValue - gemValue;
                                if (idDiff == 0 && valueDiff == 0) {
                                    if (equipIndex == 0) {
                                        gemSlot = gemNum + 1;
                                    } else {
                                        gemSlot = equipIndex + 3;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (gemSlot != 0) break;
                }

                if (gemSlot == 0 || slot == gemSlot) {
                    candidate = CItemBoxInfoEntry(
                        (replacement)->getSkillId(),
                        (replacement)->getSkillValue(),
                        (replacement)->getRank());
                }
            }
            newGems[slot - 1] = candidate;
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
            u16 id = oldGems[i].skillId;
            u32 value = oldGems[i].value;
            u8 rank = oldGems[i].rank;
            if (id == 0) {
                oldIds[oldCount] = id;
                oldValues[oldCount] = value;
                oldRanks[oldCount] = rank;
                oldCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < oldCount; j++) {
                        if (id == oldIds[j]) {
                            oldValues[j] += value;
                            for (u8 k = j + 1; k < oldCount; k++) {
                                if (id == oldIds[k]) oldValues[k] = oldValues[j];
                            }
                            found = 1;
                            oldIds[oldCount] = id;
                            oldValues[oldCount] = oldValues[j];
                            oldRanks[oldCount] = rank;
                            oldCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    oldIds[oldCount] = id;
                    oldValues[oldCount] = value;
                    oldRanks[oldCount] = rank;
                    oldCount++;
                }
            }
        }
        // The same for the new ones.
        u8 newCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = newGems[i].skillId;
            u32 value = newGems[i].value;
            u8 rank = newGems[i].rank;
            if (id == 0) {
                newIds[newCount] = id;
                newValues[newCount] = value;
                newRanks[newCount] = rank;
                newCount++;
            } else {
                u8 found = 0;
                if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", id) != 0) {
                    for (u8 j = 0; j < newCount; j++) {
                        if (id == newIds[j]) {
                            newValues[j] += value;
                            for (u8 k = j + 1; k < newCount; k++) {
                                if (id == newIds[k]) newValues[k] = newValues[j];
                            }
                            found = 1;
                            newIds[newCount] = id;
                            newValues[newCount] = newValues[j];
                            newRanks[newCount] = rank;
                            newCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    newIds[newCount] = id;
                    newValues[newCount] = value;
                    newRanks[newCount] = rank;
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

        // 1 for a skill that is new or better, 2 for one that is worse.
        u8 changes[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = newIds[i];
            s32 compareValue = newValues[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = oldValues[j];
                    if (compareId == oldIds[j]) {
                        if (compareValue > listValue) changes[i] = 1;
                        else if (compareValue < listValue) changes[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) changes[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = oldValues[i];
                if (compareId == oldIds[i]) {
                    if (compareValue > listValue) changes[i] = 1;
                    else if (compareValue < listValue) changes[i] = 2;
                    done = 1;
                }
                if (!done) changes[i] = 1;
            }
        }
        // A skill that adds up is shown once.
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = newIds[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == newIds[j]) newIds[j] = 0;
                }
            }
        }

        // Empties the eight rows.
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
            s32 value = newValues[i];
            u8 rank = newRanks[i];
            u8 change = changes[i];
            if (id == 0) continue;
            sprintf(labelName, "txt_para7%02d", row * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName(labelName, true);
            nw4r::math::VEC3 pos = ScalePaneWorldPos(labelPane, root, layoutRoot);
            // The rows go into two columns of four by turns.
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            mPage.SetSkillId((u8)idx, id);
            mPage.SetKind((u8)idx, ITEM_KIND_GEM);
            mPage.SetRank((u8)idx, rank);
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)value;
            }
            mPage.SetPos((u8)idx, pos);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), nullptr);
            if (value == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
            } else {
                u8 valueType = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (valueType != CItemBoxGemRec::VALUE_NONE) {
                    if (valueType == CItemBoxGemRec::VALUE_PERCENT || valueType == CItemBoxGemRec::VALUE_PERCENT_2) {
                        textBuffer.format("%d%s", (s32)value, BdatGetStrByTableKey("MNU_item", "name", 0x21));
                    } else {
                        textBuffer.format("%d ", (s32)value);
                    }
                } else {
                    textBuffer.format("%d ", (s32)value);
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
            if (value >= cap) {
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
                labelBlack = itemBoxInfo_captionOffBlack;
                labelWhite = itemBoxInfo_captionOffWhite;
                valueBlack = itemBoxInfo_itemValueOffBlack;
                valueWhite = itemBoxInfo_itemValueOffWhite;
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
    u32 statusBonus = GetSkillBonus(member, cf::SKILL_WEAPON_DAMAGE_UP);
    u32 effectBonus = GetGemEffect(member, GEM_SKILL_DAMAGE_LOW, data);
    return 0.01f * (damage * (s32)(effectBonus + statusBonus + 0x64));
}

s32 CItemBoxInfo::CalcDamageHigh(u16 member, s32 damage, CItemData* data) {
    u32 statusBonus = GetSkillBonus(member, cf::SKILL_WEAPON_DAMAGE_UP);
    u32 effectBonus = GetGemEffect(member, GEM_SKILL_DAMAGE_HIGH, data);
    return 0.01f * (damage * (s32)(effectBonus + statusBonus + 0x64));
}
// Sum of one gem skill (a GemSkill) over the member's equipment, with the candidate in place of the item
// it would replace. Limited by the skill's cap.
s32 CItemBoxInfo::GetGemEffect(u16 member, u32 skillId, CItemData* data) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 itemIndices[6];
    itemIndices[0] = lookup->equip.items[EquipSlots::SLOT_WEAPON];
    itemIndices[1] = lookup->equip.items[EquipSlots::SLOT_HEAD];
    itemIndices[2] = lookup->equip.items[EquipSlots::SLOT_BODY];
    itemIndices[3] = lookup->equip.items[EquipSlots::SLOT_ARM];
    itemIndices[4] = lookup->equip.items[EquipSlots::SLOT_WAIST];
    itemIndices[5] = lookup->equip.items[EquipSlots::SLOT_LEGG];
    u8 kinds[6] = {
        ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
    };
    u32 result = 0;
    for (u32 slot = 0; slot < 6; slot++) {
        s16 id = itemIndices[(u8)slot];
        if (id != -1) {
            CItemData* item = CItemBlock::getKindItem(kinds[(u8)slot], id);
            if (data != nullptr &&
                (s32)kinds[(u8)slot] == (s32)(data)->mWord.mKind)
                item = data;
            if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 gemIndex = inst2->getSlotGemId(item, j);
                    if (gemIndex != -1) {
                        CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                        if (gem != nullptr && gem->mBits != 0) {
                            CItemImpl* inst3 = gem->getImpl();
                            u16 gemSkillId = inst3->getSkillId(gem);
                            if (skillId == gemSkillId) {
                                CItemImpl* inst4 = gem->getImpl();
                                result += inst4->getSkillValue(gem);
                            }
                        }
                    } else {
                        CItemImpl* inst5 = item->getImpl();
                        CItemRec* fixedGem = inst5->getSlotGem(item, j);
                        if (fixedGem != nullptr) {
                            if (skillId == fixedGem->mSlot.mId) {
                                result += (s16)fixedGem->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (data != nullptr) {
                CItemData* newItem = nullptr;
                if ((s32)kinds[(u8)slot] ==
                    (s32)(data)->mWord.mKind)
                    newItem = data;
                if (newItem != nullptr && newItem->mBits != 0) {
                    CItemImpl* instB = newItem->getImpl();
                    u8 newCount = instB->getSlotNum(newItem);
                    for (u8 j = 0; j < newCount; j++) {
                        CItemImpl* inst2B = newItem->getImpl();
                        s16 gemIndex = inst2B->getSlotGemId(newItem, j);
                        if (gemIndex != -1) {
                            CItemData* newGem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                            if (newGem != nullptr && newGem->mBits != 0) {
                                CItemImpl* inst3B = newGem->getImpl();
                                u16 newGemSkillId = inst3B->getSkillId(newGem);
                                if (skillId == newGemSkillId) {
                                    CItemImpl* inst4B = newGem->getImpl();
                                    result += inst4B->getSkillValue(newGem);
                                }
                            }
                        } else {
                            CItemImpl* inst5B = newItem->getImpl();
                            CItemRec* newFixedGem = inst5B->getSlotGem(newItem, j);
                            if (newFixedGem != nullptr) {
                                if (skillId == newFixedGem->mSlot.mId) {
                                    result += (s16)newFixedGem->mWord.mValue;
                                }
                            }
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

// The same with a gem, the candidate, put into a slot: `slot` is a GemSlot. A candidate that is
// already set counts as absent, so it is not added twice.
s32 CItemBoxInfo::SumGemBonus(u16 member, u32 skillId, CItemData* candidate, s32 slot) {
    (void)this;
    u32 candidateKind = 0;
    u32 candidateSlot = 0;
    switch (slot) {
        case GEM_SLOT_WEAPON_1:
        case GEM_SLOT_WEAPON_2:
        case GEM_SLOT_WEAPON_3:
            candidateSlot = (u8)(slot - 1);
            candidateKind = ITEM_KIND_WEAPON;
            break;
        case GEM_SLOT_HEAD: candidateKind = ITEM_KIND_HEAD; candidateSlot = 0; break;
        case GEM_SLOT_BODY: candidateKind = ITEM_KIND_BODY; candidateSlot = 0; break;
        case GEM_SLOT_ARM: candidateKind = ITEM_KIND_ARM; candidateSlot = 0; break;
        case GEM_SLOT_WAIST: candidateKind = ITEM_KIND_WAIST; candidateSlot = 0; break;
        case GEM_SLOT_LEGG: candidateKind = ITEM_KIND_LEGG; candidateSlot = 0; break;
        default: break;
    }
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 itemIndices[6];
    itemIndices[0] = lookup->equip.items[EquipSlots::SLOT_WEAPON];
    itemIndices[1] = lookup->equip.items[EquipSlots::SLOT_HEAD];
    itemIndices[2] = lookup->equip.items[EquipSlots::SLOT_BODY];
    itemIndices[3] = lookup->equip.items[EquipSlots::SLOT_ARM];
    itemIndices[4] = lookup->equip.items[EquipSlots::SLOT_WAIST];
    itemIndices[5] = lookup->equip.items[EquipSlots::SLOT_LEGG];
    u8 kinds[6] = {
        ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
    };
    s32 sum = 0;
    // Is the candidate one of the gems already set?
    u32 found = 0;
    for (u32 i = 0; i < 6; i++) {
        s16 id = itemIndices[(u8)i];
        if (id == -1) continue;
        CItemData* item = CItemBlock::getKindItem(kinds[(u8)i], id);
        if (item == nullptr || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            CItemImpl* inst2 = item->getImpl();
            s16 gemIndex = inst2->getSlotGemId(item, (u8)j);
            if (gemIndex == -1) continue;
            CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
            if (gem == nullptr || gem->mBits == 0) continue;
            if (gem == candidate) {
                candidate = nullptr;
                found = 1;
                break;
            }
        }
        if (found) break;
    }
    for (u32 i = 0; i < 6; i++) {
        s16 id = itemIndices[(u8)i];
        if (id == -1) continue;
        u8 kind = kinds[(u8)i];
        CItemData* item = CItemBlock::getKindItem(kind, id);
        if (item == nullptr || item->mBits == 0) continue;
        CItemImpl* inst = item->getImpl();
        u8 count = inst->getSlotNum(item);
        for (u32 j = 0; (u8)j < count; j++) {
            if (candidate != nullptr && kind == candidateKind && (u8)j == candidateSlot) {
                CItemImpl* instA = candidate->getImpl();
                u16 candidateSkillId = instA->getSkillId(candidate);
                if (skillId == (u32)candidateSkillId) {
                    CItemImpl* instB = candidate->getImpl();
                    sum += (s32)instB->getSkillValue(candidate);
                }
            } else {
                CItemImpl* instC = item->getImpl();
                s16 gemIndex = instC->getSlotGemId(item, (u8)j);
                if (gemIndex != -1) {
                    CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                    if (gem != nullptr && gem->mBits != 0) {
                        CItemImpl* instD = gem->getImpl();
                        u16 gemSkillId = instD->getSkillId(gem);
                        if (skillId == (u32)gemSkillId) {
                            CItemImpl* instE = gem->getImpl();
                            sum += (s32)instE->getSkillValue(gem);
                        }
                    }
                } else {
                    CItemImpl* instF = item->getImpl();
                    CItemRec* fixedGem = instF->getSlotGem(item, (u8)j);
                    if (fixedGem != nullptr && skillId == (u32)fixedGem->mSlot.mId) {
                        sum += (s16)fixedGem->mWord.mValue;
                    }
                }
            }
        }
    }
    u16 max = (u16)BdatGetU16Direct(::cf::CfBdat::spBtlSkillListFileData, "max", skillId);
    if (max < sum) sum = max;
    return (u32)sum;
}
s32 CItemBoxInfo::GetSkillBonus(u16 member, u32 skillId) {
    cf::CActorParamSkillTable* skills;
    s32 result = 0;
    skills = &cf::CtrlObjectParamWork::getCharEntry(member)->mSkillTable;
    if (skills->TestBit(skillId) != 0) {
        result = skills->SumValues(skillId);
    }
    return result;
}

// Only for armour: reads the table of the armour, also when the item is a weapon.
u32 CItemBoxInfo::CanWearArmour(u32 member, CItemData* data) {
    if (member == 0 || data == nullptr) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* armourList = ::cf::CfBdat::spItmEquipListFileData;
    u8 result = BdatGetU8Direct(armourList, buf, BdatGetItemId(data->mWord.mId));
    return result != 0;
}
// What the armour takes off the agility, with the new item in place of the one of its kind.
u32 CItemBoxInfo::SumArmorWeight(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* armourList = ::cf::CfBdat::spItmEquipListFileData;
    u16 newType = itemId ? BdatGetItemType(itemId) : 0;
    u16 newId = itemId ? BdatGetItemId(itemId) : 0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = ITEM_KIND_HEAD; i <= ITEM_KIND_LEGG; i++) {
        u8 kind = (u8)i;
        if (kind == newType) continue;
        s16 itemIndex = -1;
        switch (kind) {
            case ITEM_KIND_HEAD: itemIndex = lookup->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = lookup->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = lookup->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = lookup->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = lookup->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        if (itemIndex == -1) continue;
        CItemData* item = CItemBlock::getKindItem((u8)i, itemIndex);
        if (item == nullptr) continue;
        if (item->mBits == 0) continue;
        result += BdatGetU8Direct(armourList, "eva_rate", BdatGetItemId(item->mWord.mId));
    }
    if (itemId != 0) {
        result += BdatGetU8Direct(armourList, "eva_rate", newId);
    }
    return result;
}
// Whether the member's equipment, with the new item put on, holds no gem at all.
u32 CItemBoxInfo::HasNoGem(u16 member, CItemData* data) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    s16 itemIndices[6];
    itemIndices[0] = lookup->equip.items[EquipSlots::SLOT_WEAPON];
    itemIndices[1] = lookup->equip.items[EquipSlots::SLOT_HEAD];
    itemIndices[2] = lookup->equip.items[EquipSlots::SLOT_BODY];
    itemIndices[3] = lookup->equip.items[EquipSlots::SLOT_ARM];
    itemIndices[4] = lookup->equip.items[EquipSlots::SLOT_WAIST];
    itemIndices[5] = lookup->equip.items[EquipSlots::SLOT_LEGG];
    u8 kinds[6] = {
        ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
    };
    for (u8 i = 0; i < 6; i++) {
        s16 id = itemIndices[i];
        if (id != -1) {
            u8 kind = kinds[i];
            CItemData* item = CItemBlock::getKindItem(kind, id);
            if (data != nullptr && kind == (s32)data->mWord.mKind) item = data;
            if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 gemIndex = inst2->getSlotGemId(item, j);
                    if (gemIndex != -1) {
                        CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                        if (gem != nullptr && gem->mBits != 0) return 0;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* fixedGem = inst3->getSlotGem(item, j);
                        if (fixedGem != nullptr && fixedGem->mSlot.mId != 0) return 0;
                    }
                }
            }
        } else {
            if (data != nullptr) {
                CItemData* item = nullptr;
                if (kinds[i] == (s32)data->mWord.mKind) item = data;
                if (item != nullptr && item->mBits != 0) {
                    CItemImpl* inst = item->getImpl();
                    u8 count = inst->getSlotNum(item);
                    for (u8 j = 0; j < count; j++) {
                        CItemImpl* inst2 = item->getImpl();
                        s16 gemIndex = inst2->getSlotGemId(item, j);
                        if (gemIndex != -1) {
                            CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                            if (gem != nullptr && gem->mBits != 0) return 0;
                        } else {
                            CItemImpl* inst3 = item->getImpl();
                            CItemRec* fixedGem = inst3->getSlotGem(item, j);
                            if (fixedGem != nullptr && fixedGem->mSlot.mId != 0) return 0;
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
            u8 race = (u8)getNpcRace(mNpcId);
            char* s;
            if (race == 0) {
                s = BdatGetStrByTableKey("MNU_relate", "name", 0x24);
            } else {
                s = BdatGetStrByTableKey("MNU_relate", "name", race + 0x1F);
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

        // Take the colours of the layout; the rows are tinted with them later.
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

        nw4r::lyt::Pane* captionPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 captionBlack = PaneGetTevColor(captionPane, 0);
        itemBoxInfo_captionBlack = captionBlack;
        GXColorS10 captionWhite = PaneGetTevColor(captionPane, 1);
        itemBoxInfo_captionWhite = captionWhite;
        itemBoxInfo_captionOffBlack.a = itemBoxInfo_captionBlack.a;
        itemBoxInfo_captionOffWhite.a = itemBoxInfo_captionWhite.a;

        nw4r::lyt::Pane* itemValuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 itemValueBlack = PaneGetTevColor(itemValuePane, 0);
        itemBoxInfo_itemValueBlack = itemValueBlack;
        GXColorS10 itemValueWhite = PaneGetTevColor(itemValuePane, 1);
        itemBoxInfo_itemValueWhite = itemValueWhite;
        itemBoxInfo_itemValueOffBlack.a = itemBoxInfo_itemValueBlack.a;
        itemBoxInfo_itemValueOffWhite.a = itemBoxInfo_itemValueWhite.a;

        ShowMembers();

        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd00",
                      BdatGetStrByTableKey("MNU_item", "name", 6), nullptr);
        LayoutSetTextBoxFmtValue(mpLayout, "txt_scnd02",
                      BdatGetStrByTableKey("MNU_item", "name", 9), nullptr);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd01", (u8)0);
        setLayoutTextBoxNumber(mpLayout, "txt_scnd03", (u8)0);
        mpLayout->GetRootPane()->FindPaneByName("nul_scnd", true)->SetVisible(false);

        nw4r::lyt::Pane* statRoot = mpLayout->GetRootPane();
        mHpValue = statRoot->FindPaneByName("txt_value703", true);
        mHpLabel = statRoot->FindPaneByName("txt_para703", true);
        mMaxHpValue = statRoot->FindPaneByName("txt_value704", true);
        mHpSeparator = statRoot->FindPaneByName("txt_para704", true);
        mStrengthValue = statRoot->FindPaneByName("txt_value705", true);
        mStrengthLabel = statRoot->FindPaneByName("txt_para705", true);
        mAgilityValue = statRoot->FindPaneByName("txt_value708", true);
        mAgilityLabel = statRoot->FindPaneByName("txt_para708", true);
        mEtherValue = statRoot->FindPaneByName("txt_value710", true);
        mEtherLabel = statRoot->FindPaneByName("txt_para710", true);
        mAttackValue = statRoot->FindPaneByName("txt_value706", true);
        mAttackLabel = statRoot->FindPaneByName("txt_para706", true);
        mDefenseValue = statRoot->FindPaneByName("txt_value712", true);
        mDefenseLabel = statRoot->FindPaneByName("txt_para713", true);
        mEtherDefenseValue = statRoot->FindPaneByName("txt_value714", true);
        mEtherDefenseLabel = statRoot->FindPaneByName("txt_para716", true);
        mCritRateValue = statRoot->FindPaneByName("txt_value709", true);
        mCritRateLabel = statRoot->FindPaneByName("txt_para709", true);
        mGuardRateValue = statRoot->FindPaneByName("txt_value715", true);
        mGuardRateLabel = statRoot->FindPaneByName("txt_para717", true);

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

CItemBoxInfo2::CItemBoxInfo2(u8 kind, u16 npcId)
    : mArcFile(nullptr), mIconFile(nullptr), mArcResAcc(nullptr), mTexArcResAcc(nullptr), mpLayout(nullptr),
      mAnimIn(nullptr), mAnimInfoIn(nullptr),
      mHpValue(nullptr), mHpLabel(nullptr), mMaxHpValue(nullptr), mHpSeparator(nullptr), mStrengthValue(nullptr),
      mStrengthLabel(nullptr), mAgilityValue(nullptr), mAgilityLabel(nullptr), mEtherValue(nullptr), mEtherLabel(nullptr),
      mAttackValue(nullptr), mAttackLabel(nullptr), mDefenseValue(nullptr), mDefenseLabel(nullptr), mEtherDefenseValue(nullptr),
      mEtherDefenseLabel(nullptr), mCritRateValue(nullptr), mCritRateLabel(nullptr), mGuardRateValue(nullptr), mGuardRateLabel(nullptr),
      mActive(0), mState(0), mReady(0), mIdle(1),
      mKind(kind), mNpcId(npcId) {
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

// Place of the picture of a party member.
nw4r::math::VEC3 CItemBoxInfo2::GetMemberPos(u8 index) {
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
        BdatHeader* weaponList = ::cf::CfBdat::spItmWpnListFileData;
        BdatGetItemType(itemId);
        u16 id = BdatGetItemId(itemId);
        rec.damageLow = BdatGetU16Direct(weaponList, "dmg_low", id);
        rec.damageHigh = BdatGetU16Direct(weaponList, "dmg_hi", id);
        rec.defense = BdatGetU8Direct(weaponList, "arm_phy", id);
        rec.etherDefense = BdatGetU8Direct(weaponList, "arm_eth", id);
        rec.critRate = BdatGetU8Direct(weaponList, "att_lev", id);
        rec.interval = BdatGetU8Direct(weaponList, "speed", id) / 10.0f;
        rec.guardRate = BdatGetU8Direct(weaponList, "grd_rate", id);
        if (BdatGetU8Direct(weaponList, "flag", id) & cf::CtrlObjectParamItemStats::WEAPON_GROWS) {
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(cf::CHARA_SHULK);
            u16 level = lookup->getTableLevel();
            rec.damageLow = 1.4f * (f32)(rec.damageLow * level);
            u32 tableLevel = lookup->getTableLevel();
            rec.damageHigh = (s16)(1.5f * (f32)(rec.damageHigh * (u16)tableLevel));
            if (rec.damageLow >= 999) rec.damageLow = 999;
            if (rec.damageHigh >= 999) rec.damageHigh = 999;
        }
        for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
            u8 pcId = getPartyPcId(i);
            char buf[0x20];
            sprintf(buf, "equip_pc%d", (u8)pcId);
            rec.equipable[(u8)i] = BdatGetU8Direct(weaponList, buf, id) != 0;
            if ((u8)pcId == 0xb && id == 0x4c) rec.equipable[(u8)i] = 1;
            if (rec.equipable[(u8)i] == 0) continue;
            rec.interval += getAttackInterval((u8)pcId);
            cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
            CItemData* item = CItemBlock::getKindItem(ITEM_KIND_WEAPON, lookup->equip.items[EquipSlots::SLOT_WEAPON]);
            if (item == nullptr || item->mBits == 0) continue;
            u32 oldId = BdatGetItemId(item->mWord.mId);
            u16 oldDamageLow = BdatGetU16Direct(weaponList, "dmg_low", oldId);
            u16 oldDamageHigh = BdatGetU16Direct(weaponList, "dmg_hi", oldId);
            f32 oldInterval = (f32)(BdatGetU8Direct(weaponList, "speed", oldId) / 10.0f);
            f32 oldDamageRate = calcDamageRate((u32)oldDamageLow, (u32)oldDamageHigh, 0, oldInterval);
            u8 oldDefense = BdatGetU8Direct(weaponList, "arm_phy", oldId);
            u8 oldEtherDefense = BdatGetU8Direct(weaponList, "arm_eth", oldId);
            // The original compares the rate before it is set for the new weapon (below).
            if (rec.damageRate > oldDamageRate) rec.damageChange[(u8)i] = 1;
            else if (rec.damageRate < oldDamageRate) rec.damageChange[(u8)i] = 2;
            else rec.damageChange[(u8)i] = 0;
            if (rec.defense > oldDefense) rec.defenseChange[(u8)i] = 1;
            else if (rec.defense < oldDefense) rec.defenseChange[(u8)i] = 2;
            else rec.defenseChange[(u8)i] = 0;
            if (rec.etherDefense > oldEtherDefense) rec.etherDefenseChange[(u8)i] = 1;
            else if (rec.etherDefense < oldEtherDefense) rec.etherDefenseChange[(u8)i] = 2;
            else rec.etherDefenseChange[(u8)i] = 0;
        }
        rec.damageRate = calcDamageRate((u16)rec.damageLow, (u16)rec.damageHigh, 0, rec.interval);
    }
    return rec;
}
// As CItemBoxInfo::BuildArmourRec, but an item number of 0 gives an empty record.
CItemBoxArmourRec CItemBoxInfo2::BuildArmourRec(u16 item) {
    CItemBoxArmourRec rec;
    if (item == 0) {
        memset(&rec, 0, 0x1C);
        return rec;
    }
    BdatHeader* armourList = ::cf::CfBdat::getItmEquipList();
    u16 type = BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    rec.defense = BdatGetU8Direct(armourList, "arm_phy", id);
    rec.etherDefense = BdatGetU8Direct(armourList, "arm_eth", id);
    rec.weight = BdatGetU8Direct(armourList, "eva_rate", id);
    u8 armType = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, "arm_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 pcId = getPartyPcId(i);
        char buf[0x20];
        sprintf(buf, "pc%d", (u8)pcId);
        rec.equipable[(u8)i] = BdatGetU8Direct(::cf::CfBdat::spItmEquipListFileData, buf, id) != 0;
        if (rec.equipable[(u8)i] == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
        cf::CActorParamSkillTable* skills = &member->mSkillTable;
        // Medium and heavy armour also need the member's skill for it.
        if ((u8)armType == ARM_TYPE_HEAVY) {
            if (skills->TestBit(cf::SKILL_WEARS_HEAVY_ARMOUR) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        } else if ((u8)armType == ARM_TYPE_MEDIUM) {
            if (skills->TestBit(cf::SKILL_WEARS_MEDIUM_ARMOUR) == 0) {
                rec.equipable[(u8)i] = 0;
                continue;
            }
        }
        s16 itemIndex = -1;
        switch ((u16)type) {
            case ITEM_KIND_HEAD: itemIndex = member->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = member->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = member->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = member->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = member->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        if (itemIndex < 0) continue;
        CItemData* equipped = CItemBlock::getKindItem((u16)type, itemIndex);
        if (equipped == nullptr || equipped->mBits == 0) continue;
        u32 oldId = BdatGetItemId(equipped->mWord.mId);
        u8 oldDefense = BdatGetU8Direct(armourList, "arm_phy", oldId);
        u8 oldEtherDefense = BdatGetU8Direct(armourList, "arm_eth", oldId);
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
    u16 skillId;
    u32 spaced;
    CItemData* item = data != nullptr ? data : nullptr;
    BdatHeader* skillList = ::cf::CfBdat::spBtlSkillListFileData;
    if (data == nullptr) {
        BdatGetItemType(itemId);
    }
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        skillId = inst->getSkillId(item);
    } else {
        skillId = BdatGetItemId(itemId);
    }
    u32 rank;
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        rank = (u16)inst->getRank(item);
    } else {
        rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", itemId);
    }
    CItemBoxGemRec rec;
    rec.rank = (u8)rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    char* noValueText = BdatGetStrByTableKey("MNU_shop", "name", 0xf);
    if (data != nullptr) {
        CItemImpl* inst = item->getImpl();
        sprintf(rec.value, "%d", inst->getSkillValue(item));
    } else {
        sprintf(rec.value, "%s", noValueText);
    }
    rec.valueType = BdatGetU8Direct(skillList, "rvs_type", (u16)skillId);
    rec.element = BdatGetU8Direct(skillList, "atr_type", (u16)skillId);
    rec.color = 0xFFFFFFFF;
    switch (rec.element) {
        case cf::ELEMENT_FIRE: rec.color = 0xFF0000FF; break;
        case cf::ELEMENT_WATER: rec.color = 0x0000FFFF; break;
        case cf::ELEMENT_ELECTRIC: rec.color = 0xFFFF00FF; break;
        case cf::ELEMENT_ICE: rec.color = 0x00FFFFFF; break;
        case cf::ELEMENT_WIND: rec.color = 0x00FF00FF; break;
        case cf::ELEMENT_EARTH: rec.color = 0x775544FF; break;
    }
    sprintf(rec.text, "%s", BdatGetStrDirect(skillList, "rvs_caption", (u16)skillId));
    spaced = 1;
    if (CDeviceSC::getLanguage() != SC_LANG_FR) {
        if (CDeviceSC::getLanguage() != SC_LANG_DE) {
            spaced = 0;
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
                        if (spaced) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                    case CItemBoxGemRec::VALUE_PERCENT_2:
                        if (spaced) sprintf(tagText, "<col=red>%s %%<col=def>", rec.value);
                        else sprintf(tagText, "<col=red>%s%%<col=def>", rec.value);
                        break;
                }
                break;
            case '2': {
                cur++;
                // The other way round than in GetSkillText, so the chance is that of another rank. Nobody shows this text.
                const char* labels[7] = { "", itemBoxRankS, itemBoxRankA, itemBoxRankB,
                                          itemBoxRankC, itemBoxRankD, itemBoxRankE };
                u8 chance = BdatGetU8Direct(skillList, labels[rec.rank], (u16)skillId);
                if (spaced) sprintf(tagText, "<col=red>%d %%<col=def>", chance);
                else sprintf(tagText, "<col=red>%d%%<col=def>", chance);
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
    u16 id = BdatGetItemId(item);
    CItemBoxCollectRec r;
    r.type = BdatGetU8Direct(tbl, "type", id);
    r.typeName = BdatGetStrByTableKey("MNU_collect", "name", r.type);
    r.mapId = BdatGetU8Direct(tbl, "mapID", id);
    if (r.mapId == 0x1A) {
        r.mapName = BdatGetStrByTableKey("MNU_collect", "name", 0x14);
    } else {
        r.mapName = BdatGetStrDirect(::cf::CfBdat::spFldMapListFileData, "name", r.mapId);
    }
    return r;
}

CItemBoxArtsBookRec CItemBoxInfo2::BuildArtsBookRec(u16 item) {
    BdatHeader* artsBookList = ::cf::CfBdat::spItmArtsListFileData;
    BdatGetItemType(item);
    u16 id = BdatGetItemId(item);
    CItemBoxArtsBookRec rec;
    rec.category = BdatGetU8Direct(artsBookList, "memory_type", id);
    u8 pcId = BdatGetU8Direct(artsBookList, "pc_type", id);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 memberId = getPartyPcId(i);
        rec.selected[(u8)i] = memberId == (u8)pcId;
    }
    u8 artsId = BdatGetU8Direct(artsBookList, "get_arts", id);
    u8 artsIndex = BdatGetU8ByTableKey("pc_arts", "idx", (u8)artsId);
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry((u8)pcId);
    u8 weaponType = (u8)lookup->getWeaponType();
    rec.learned = false;
    cf::CtrlObjectParamArtsState* entry = &lookup->artsTable.rows[weaponType].arts[artsIndex];
    switch (rec.category) {
        case CItemBoxArtsBookRec::BOOK_LEARN: if (entry->mLevel != 0) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT: if ((entry->mFlags >> 7) & 1) rec.learned = true; break;
        case CItemBoxArtsBookRec::BOOK_LEVEL_LIMIT_HIGH: if ((entry->mFlags >> 6) & 1) rec.learned = true; break;
    }
    return rec;
}
// As CItemBoxInfo::BuildCrystalRec without the skill ids.
CItemBoxCrystalRec CItemBoxInfo2::BuildCrystalRec(u16 item, CItemData* data) {
    CItemData* crystal = data != nullptr ? data : nullptr;
    BdatGetItemType(item);
    BdatGetItemId(item);
    u32 rank = crystal->getImpl()->getRank(crystal);
    CItemBoxCrystalRec rec;
    rec.rank = rank;
    rec.rankName = BdatGetStrByTableKey("MNU_item", "name", 0x1e - ((u8)rank - 1));
    rec.count = 0;
    for (u32 i = 0; i < 4; i++) {
        u32 skillId = (u16)crystal->getImpl()->getSlotSkillId(crystal, (u8)i);
        if ((s32)skillId > 0) {
            rec.names[rec.count] =
                BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", skillId);
            rec.values[rec.count] = crystal->getImpl()->getSlotSkillValue(crystal, (u8)i);
            rec.count++;
        }
    }
    return rec;
}

// Values of a weapon and the members that can use it.
void CItemBoxInfo2::ShowWeapon(u16 itemId, CItemData* data, u8 partyIndex) {
    ClearWeapon();
    CItemBoxWeaponRec weapon = BuildWeaponRec(itemId);
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 canEquip = weapon.equipable[(u8)i];
        u32 color = 0x777777FF;
        if (canEquip != 0) color = 0xFFFFFFFF;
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
            canEquip ? mHighlightBlack : dimA,
            canEquip ? mHighlightWhite : dimB,
        };
        sprintf(paneName, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(paneName, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (canEquip != 0 && (data != nullptr || itemId != 0)) {
            u8 pcId = (u8)getPartyPcId((u8)i);
            if (pcId != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
                CItemData* equipped = CItemBlock::getKindItem(ITEM_KIND_WEAPON, member->equip.items[EquipSlots::SLOT_WEAPON]);
                if (equipped != nullptr && equipped->mBits != 0) {
                    if (data == equipped || itemId == (u32)(equipped->mWord.mId)) {
                        char markName[0x20];
                        sprintf(markName, "pic_eq%02d", (u8)i + 1);
                        u8 shownPcId = getPartyPcId(partyIndex);
                        TPLPalette* tex;
                        if ((s32)pcId == (s32)shownPcId) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                        }
                        if (tex == nullptr) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
                        }
                        if (tex != nullptr) {
                            PaneSetTexPaletteByName(mpLayout, markName, tex);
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
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 canEquip = record.equipable[(u8)i];
        u32 color = 0x777777FF;
        if (canEquip != 0) color = 0xFFFFFFFF;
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
            canEquip ? mHighlightBlack : dimA,
            canEquip ? mHighlightWhite : dimB,
        };
        sprintf(buf, "pic_pcbs%02d", (u8)i + 1);
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(buf, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* obj = pane->GetMaterial();
            for (u32 j = 0; j < 2; j++) {
                obj->SetTevColor((u8)j, colors[(u8)j]);
            }
        }
        if (canEquip != 0 && (data != nullptr || itemId != 0)) {
            int pcId = getPartyPcId(i);
            if (pcId != 0) {
                cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
                u16 kind = BdatGetItemType(itemId);
                s16 itemIndex = -1;
                switch (kind) {
                    case ITEM_KIND_HEAD: itemIndex = member->equip.items[EquipSlots::SLOT_HEAD]; break;
                    case ITEM_KIND_BODY: itemIndex = member->equip.items[EquipSlots::SLOT_BODY]; break;
                    case ITEM_KIND_ARM: itemIndex = member->equip.items[EquipSlots::SLOT_ARM]; break;
                    case ITEM_KIND_WAIST: itemIndex = member->equip.items[EquipSlots::SLOT_WAIST]; break;
                    case ITEM_KIND_LEGG: itemIndex = member->equip.items[EquipSlots::SLOT_LEGG]; break;
                }
                CItemData* equipped = CItemBlock::getKindItem((u16)kind, itemIndex);
                if (equipped != nullptr && equipped->mBits != 0) {
                    if (data == equipped || itemId == (equipped->mWord.mId)) {
                        char bufName[0x20];
                        sprintf(bufName, "pic_eq%02d", (u8)i + 1);
                        TPLPalette* tex;
                        if (pcId == getPartyPcId(partyIndex)) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq01.tpl", nullptr));
                        } else {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_reg00_eq00.tpl", nullptr));
                        }
                        if (tex == nullptr) {
                            tex = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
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
    CItemBoxArtsBookRec book = BuildArtsBookRec(itemId);
    const char* tbl = "MNU_item";
    const char* col = "name";
    u32 row = 0x2c;
    if (book.learned) row = 0x2b;
    char* label = BdatGetStrByTableKey(tbl, col, row);
    LayoutSetTextBoxFmtValue(mpLayout, "txt_para80", label, nullptr);
    u32 color;
    for (u32 i = 0; (u8)i < (u8)getPartyCount(); i++) {
        u8 flag = book.selected[(u8)i];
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
    if ((s8)vals.value[0] == '0') {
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

    u16 skillId;
    if (data != nullptr) {
        skillId = item->getImpl()->getSkillId(item);
    } else {
        skillId = BdatGetItemId(itemId);
    }
    u8 attach = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "attach", (u16)skillId);
    char* label = BdatGetStrByTableKey("MNU_item", "name", (u8)attach + 0x15);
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
        int pcId = getPartyPcId(i);
        if (pcId == 0) continue;
        cf::CtrlObjectParamEntry* member = cf::CtrlObjectParamWork::getCharEntry(pcId);
        // What the member wears, weapon first.
        u8 kinds[6] = {
            ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
        };
        s16 ids[6] = {
            member->equip.items[EquipSlots::SLOT_WEAPON], member->equip.items[EquipSlots::SLOT_HEAD],
            member->equip.items[EquipSlots::SLOT_BODY], member->equip.items[EquipSlots::SLOT_ARM],
            member->equip.items[EquipSlots::SLOT_WAIST], member->equip.items[EquipSlots::SLOT_LEGG]
        };
        for (u32 j = 0; (u8)j < 6; j++) {
            CItemData* equipped = CItemBlock::getKindItem(kinds[(u8)j], ids[(u8)j]);
            if (equipped == nullptr || equipped->mBits == 0) continue;
            u8 cnt = equipped->getImpl()->getSlotNum(equipped);
            for (u32 k = 0; (u8)k < cnt; k++) {
                int gemIndex =
                    equipped->getImpl()->getSlotGemId(equipped, (u8)k);
                CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                if (gem == nullptr || gem->mBits == 0 || data != gem) continue;
                char buf2[0x20];
                sprintf(buf2, "pic_eq%02d", (u8)i + 1);
                TPLPalette* tex;
                if (pcId == getPartyPcId(partyIndex)) {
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
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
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
    PaneSetTevColorsByName(mpLayout, "txt_para01", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para10", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para11", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para04", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para08", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
    PaneSetTevColorsByName(mpLayout, "txt_para22", &itemBoxInfo_captionOffBlack, &itemBoxInfo_captionOffWhite);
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
        nw4r::lyt::Pane* pane = mpLayout->GetRootPane()->FindPaneByName(text, true);
        if (pane != nullptr) {
            nw4r::lyt::Material* material = pane->GetMaterial();
            for (u32 k = 0; k < 2; k++) {
                material->SetTevColor((u8)k, args[(u8)k]);
            }
        }
        sprintf(text, "pic_eq%02d", slot);
        TPLPalette* icon = static_cast<TPLPalette*>(mArcResAcc->GetResource(nw4r::lyt::ArcResourceAccessor::RES_TYPE_TEXTURE, "mf00_com00_dmy.tpl", nullptr));
        if (icon != nullptr) {
            PaneSetTexPaletteByName(mpLayout, text, icon);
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
                nw4r::lyt::Material* material = pane3->GetMaterial();
                for (u32 j = 0; j < 2; j++) {
                    material->SetTevColor((u8)j, args[(u8)j]);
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
struct CItemBoxInfo2Entry {
    CItemBoxInfo2Entry(u16 id = 0, u32 v = 0, u8 skillRank = 0);

    u16 skillId;
    u32 value;
    u8 rank;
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

    // ---- the member ----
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

    cf::CActorStats* totalStats = stats->getTotalStats();
    cf::CActorStats* tableStats = stats->getTableStats();
    cf::CActorStatRates* rateBonus = stats->getRateBonusSum();
    charObj->equip.getStats(EquipSlots::SLOT_WEAPON);

    // ---- weight of the armour, less what a skill takes off ----
    s32 weightSum = (s32)SumArmorWeight(member, 0);
    u32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
    if (weightReduction != 0) {
        weightSum = weightSum - (s32)weightReduction;
        if (weightSum < 0) weightSum = 0;
    }

    // ---- the values as they are now ----
    s32 ether = (s32)(0.01f * ((100.0f + (f32)rateBonus->eth) * (f32)(totalStats->eth + GetGemEffect(member, GEM_SKILL_ETHER, 0))));
    s32 strength = (s32)(0.01f * ((100.0f + (f32)rateBonus->str) * (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
    s16 etherDefense = 0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, 0)));
    s16 agility = (0.01f * ((100.0f + (f32)rateBonus->agi) * (f32)(totalStats->agi + GetGemEffect(member, GEM_SKILL_AGILITY, 0) - weightSum)));
    s32 defense = (s32)(0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, 0))));
    s32 critRate = (s32)(0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, 0))));
    // Nothing shows maxHpStat, but retail works it out.
    s16 maxHpStat = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp * (f32)(rateBonus->maxHp +
        GetGemEffect(member, GEM_SKILL_MAX_HP, 0)))));

    // With SKILL_NO_GEMS the bars are worked out again: it raises them while no gem is worn.
    if (HasNoGem(member, 0)) {
        s32 equipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
        if (equipBonus != 0) {
            ether = (s32)(0.01f * ((100.0f + (f32)rateBonus->eth + (f32)equipBonus) * (f32)(totalStats->eth + GetGemEffect(member,
                GEM_SKILL_ETHER, 0))));
            strength = (s32)(0.01f * ((100.0f + (f32)rateBonus->str + (f32)equipBonus) * (f32)(totalStats->str + GetGemEffect(member,
                GEM_SKILL_STRENGTH, 0))));
            agility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)equipBonus) *
                (f32)(totalStats->agi + GetGemEffect(member, GEM_SKILL_AGILITY, 0) - weightSum)));
            maxHpStat = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (equipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, 0))))));
        }
    }

    // ---- damage with the weapon in use ----
    {
        CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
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

        // ---- all in the normal colours ----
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

    // ---- the values with the new item, coloured by the change ----
    if (canEquip != 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        s32 oldEquipBonus = 0;
        s32 newEquipBonus = 0;
        if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
        if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);

        // ether
        s16 strengthDelta = 0;
        {
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, GEM_SKILL_ETHER, 0))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, GEM_SKILL_ETHER, itemId))));
            s16 etherDelta = (s16)(newEther - oldEther);
            LayoutSetTextBoxInt(mEtherValue, newEther);
            ITEMBOX_DELTA_COLOR(mEtherValue, mEtherLabel, etherDelta);
        }

        // strength
        {
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, itemId))));
            strengthDelta = (s16)(newStrength - oldStrength);
            LayoutSetTextBoxInt(mStrengthValue, newStrength);
            ITEMBOX_DELTA_COLOR(mStrengthValue, mStrengthLabel, strengthDelta);
        }

        // agility
        {
            s16 agilityBase = totalStats->agi;
            s32 weightSum = SumArmorWeight(member, 0);
            s32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                weightSum -= weightReduction;
                if (weightSum < 0) weightSum = 0;
            }
            agilityBase -= (s16)weightSum;
            if (agilityBase <= 0) agilityBase = 1;
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) * (f32)(agilityBase + GetGemEffect(member,
                GEM_SKILL_AGILITY, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)newEquipBonus) * (f32)(agilityBase + GetGemEffect(member,
                GEM_SKILL_AGILITY, itemId))));
            s16 agilityDelta = (s16)(newAgility - oldAgility);
            LayoutSetTextBoxInt(mAgilityValue, newAgility);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }

        // maximum HP
        {
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, 0))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, itemId))))));
            if (oldMaxHp > 9999) oldMaxHp = 9999;
            if (newMaxHp > 9999) newMaxHp = 9999;
            s16 maxHpDelta = (s16)(newMaxHp - oldMaxHp);
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            ITEMBOX_DELTA_COLOR3(mHpValue, mMaxHpValue, mHpSeparator, mHpLabel, maxHpDelta);
        }
        s16 itemIndex = 0;
        switch (type) {
        case ITEM_KIND_WEAPON: itemIndex = charObj->equip.items[EquipSlots::SLOT_WEAPON]; break;
        case ITEM_KIND_HEAD: itemIndex = charObj->equip.items[EquipSlots::SLOT_HEAD]; break;
        case ITEM_KIND_BODY: itemIndex = charObj->equip.items[EquipSlots::SLOT_BODY]; break;
        case ITEM_KIND_ARM: itemIndex = charObj->equip.items[EquipSlots::SLOT_ARM]; break;
        case ITEM_KIND_WAIST: itemIndex = charObj->equip.items[EquipSlots::SLOT_WAIST]; break;
        case ITEM_KIND_LEGG: itemIndex = charObj->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        CItemData* item = CItemBlock::getKindItem(type, itemIndex);
        if (type == ITEM_KIND_WEAPON) {
            CItemBoxWeaponRec oldWeapon = BuildWeaponRec(GetFilledItemId(item));
            CItemBoxWeaponRec newWeapon = BuildWeaponRec(itemId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, itemId))));
            // oldAttackLow is not used, but retail works it out.
            s32 oldAttackLow = (s32)oldStrength + CalcDamageLow(member, (u16)oldWeapon.damageLow, 0);
            s32 oldAttackHigh = (s32)oldStrength + CalcDamageHigh(member, (u16)oldWeapon.damageHigh, 0);
            s32 newAttackLow = (s32)newStrength + CalcDamageLow(member, (u16)newWeapon.damageLow, itemId);
            s32 newAttackHigh = (s32)newStrength + CalcDamageHigh(member, (u16)newWeapon.damageHigh, itemId);
            if (newAttackLow > newAttackHigh) newAttackLow = newAttackHigh;
            s16 attackDelta = (s16)(newAttackHigh - oldAttackHigh);
            newWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldWeapon.etherDefense) + newWeapon.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, itemId))));
            oldWeapon.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member,
                GEM_SKILL_ETHER_DEFENSE, 0))));
            newWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldWeapon.defense) + newWeapon.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, itemId))));
            oldWeapon.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, 0))));
            newWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) *
                (f32)((totalStats->critRate - oldWeapon.critRate) + newWeapon.critRate + GetGemEffect(member, GEM_SKILL_CRIT_RATE, itemId))));
            oldWeapon.critRate = (0.01f * ((100.0f + (f32)rateBonus->critRate) * (f32)(totalStats->critRate + GetGemEffect(member,
                GEM_SKILL_CRIT_RATE, 0))));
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
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            // Skills raise the defences of armour by its type.
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            switch (oldArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (v != 0) {
                        oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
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
                    s32 v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (v != 0) {
                        newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            // weight
            s32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[EquipSlots::SLOT_HEAD] +
                                  charObj->equip.items[EquipSlots::SLOT_BODY] +
                                  charObj->equip.items[EquipSlots::SLOT_ARM] +
                                  charObj->equip.items[EquipSlots::SLOT_WAIST] +
                                  charObj->equip.items[EquipSlots::SLOT_LEGG]);
            if (slotSum <= -5) {
                GetSkillBonus(member, cf::SKILL_UNARMOURED_EVASION);
            }
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, itemId))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, 0))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, itemId))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, 0))));
            s16 defenseDelta = (s16)(newArmor.defense - oldArmor.defense);
            s16 etherDefenseDelta = (s16)(newArmor.etherDefense - oldArmor.etherDefense);
            s16 agilityDelta;
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, GEM_SKILL_AGILITY, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                GEM_SKILL_AGILITY, itemId))));
            if (oldAgility <= 0) oldAgility = 1;
            if (newAgility <= 0) newAgility = 1;
            agilityDelta = (s16)(newAgility - oldAgility);
            s32 attackDelta = 0;
            // the values that need the weapon in use
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, itemId))));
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
            ITEMBOX_DELTA_COLOR(mAttackValue, mAttackLabel, attackDelta);
            ITEMBOX_DELTA_COLOR(mDefenseValue, mDefenseLabel, defenseDelta);
            ITEMBOX_DELTA_COLOR(mEtherDefenseValue, mEtherDefenseLabel, etherDefenseDelta);
            ITEMBOX_DELTA_COLOR(mAgilityValue, mAgilityLabel, agilityDelta);
        }

    } else if (canEquip == 0 && (type == ITEM_KIND_WEAPON || (type >= ITEM_KIND_HEAD && type <= ITEM_KIND_LEGG))) {
        if (type != ITEM_KIND_WEAPON && CanWearArmour(member, itemId)) {
            s16 itemIndex = 0;
            switch (type) {
                case ITEM_KIND_HEAD: itemIndex = charObj->equip.items[EquipSlots::SLOT_HEAD]; break;
                case ITEM_KIND_BODY: itemIndex = charObj->equip.items[EquipSlots::SLOT_BODY]; break;
                case ITEM_KIND_ARM: itemIndex = charObj->equip.items[EquipSlots::SLOT_ARM]; break;
                case ITEM_KIND_WAIST: itemIndex = charObj->equip.items[EquipSlots::SLOT_WAIST]; break;
                case ITEM_KIND_LEGG: itemIndex = charObj->equip.items[EquipSlots::SLOT_LEGG]; break;
            }
            CItemData* item = CItemBlock::getKindItem(type, itemIndex);
            CItemBoxArmourRec oldArmor = BuildArmourRec(GetFilledItemId(item));
            CItemBoxArmourRec newArmor = BuildArmourRec(itemId);
            oldArmor.weight = (s16)SumArmorWeight(member, GetFilledItemId(item));
            newArmor.weight = (s16)SumArmorWeight(member, itemId);
            s32 oldEquipBonus = 0;
            s32 newEquipBonus = 0;
            if (HasNoGem(member, 0)) oldEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            if (HasNoGem(member, itemId)) newEquipBonus = GetSkillBonus(member, cf::SKILL_NO_GEMS);
            // The three values without the new item (oldEther, oldStrength, oldMaxHp) are not used, but retail works them out.
            s16 oldEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)oldEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, GEM_SKILL_ETHER, 0))));
            s16 newEther = (0.01f * ((100.0f + (f32)rateBonus->eth + (f32)newEquipBonus) * (f32)(totalStats->eth +
                GetGemEffect(member, GEM_SKILL_ETHER, itemId))));
            LayoutSetTextBoxInt(mEtherValue, (s16)newEther);
            s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) * (f32)(totalStats->str +
                GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
            s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, itemId))));
            LayoutSetTextBoxInt(mStrengthValue, (s16)newStrength);
            s16 oldMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (oldEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, 0))))));
            s16 newMaxHp = (totalStats->maxHp + (f32)RoundHalfAway0(0.01f * (tableStats->maxHp *
                (f32)(rateBonus->maxHp + (newEquipBonus + GetGemEffect(member, GEM_SKILL_MAX_HP, itemId))))));
            if (newMaxHp > 9999) newMaxHp = 9999;
            if (stats->getHp() > (f32)newMaxHp) {
                LayoutSetTextBoxInt(mHpValue, newMaxHp);
            }
            LayoutSetTextBoxInt(mMaxHpValue, newMaxHp);
            // Skills raise the defences of armour by its type.
            u8 oldArmorType = BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "arm_type", BdatGetItemId(GetFilledItemId(item)));
            switch (oldArmorType) {
                case ARM_TYPE_HEAVY: {
                    s32 v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (v != 0) {
                        oldArmor.etherDefense = (s16)(oldArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        oldArmor.defense = (s16)(s32)((f32)oldArmor.defense * scale);
                        oldArmor.etherDefense = (s16)(s32)((f32)oldArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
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
                    s32 v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    v = GetSkillBonus(member, cf::SKILL_HEAVY_ARMOUR_ARM_ETH_ADD);
                    if (v != 0) {
                        newArmor.etherDefense = (s16)(newArmor.etherDefense + (s16)v);
                    }
                    break;
                }
                case ARM_TYPE_MEDIUM: {
                    s32 v = GetSkillBonus(member, cf::SKILL_MEDIUM_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
                case ARM_TYPE_LIGHT: {
                    s32 v = GetSkillBonus(member, cf::SKILL_LIGHT_ARMOUR_UP);
                    if (v != 0) {
                        f32 scale = 100.0f + (f32)v; scale *= 0.01f;
                        newArmor.defense = (s16)(s32)((f32)newArmor.defense * scale);
                        newArmor.etherDefense = (s16)(s32)((f32)newArmor.etherDefense * scale);
                    }
                    break;
                }
            }
            // weight
            s32 weightReduction = GetSkillBonus(member, cf::SKILL_EQUIP_EVASION_CUT);
            if (weightReduction != 0) {
                oldArmor.weight = (s16)(oldArmor.weight - (s16)weightReduction);
                newArmor.weight = (s16)(newArmor.weight - (s16)weightReduction);
                if (oldArmor.weight < 0) oldArmor.weight = 0;
                if (newArmor.weight < 0) newArmor.weight = 0;
            }
            s16 slotSum = (s16)(charObj->equip.items[EquipSlots::SLOT_HEAD] +
                                  charObj->equip.items[EquipSlots::SLOT_BODY] +
                                  charObj->equip.items[EquipSlots::SLOT_ARM] +
                                  charObj->equip.items[EquipSlots::SLOT_WAIST] +
                                  charObj->equip.items[EquipSlots::SLOT_LEGG]);
            if (slotSum <= -5) {
                GetSkillBonus(member, cf::SKILL_UNARMOURED_EVASION);
            }
            newArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) *
                (f32)((totalStats->armEth - oldArmor.etherDefense) + newArmor.etherDefense + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, itemId))));
            oldArmor.etherDefense = (0.01f * ((100.0f + (f32)rateBonus->armEth) * (f32)(totalStats->armEth + GetGemEffect(member, GEM_SKILL_ETHER_DEFENSE, 0))));
            newArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) *
                (f32)((totalStats->armPhy - oldArmor.defense) + newArmor.defense + GetGemEffect(member, GEM_SKILL_DEFENSE, itemId))));
            oldArmor.defense = (0.01f * ((100.0f + (f32)rateBonus->armPhy) * (f32)(totalStats->armPhy + GetGemEffect(member, GEM_SKILL_DEFENSE, 0))));
            // oldAgility is not used, but retail works it out.
            s16 oldAgility = (0.01f * ((100.0f + (f32)rateBonus->agi + (f32)oldEquipBonus) *
                (f32)((totalStats->agi - oldArmor.weight) + GetGemEffect(member, GEM_SKILL_AGILITY, 0))));
            s16 newAgility = (0.01f * ((100.0f + (f32)newEquipBonus) * (f32)((totalStats->agi - newArmor.weight) + GetGemEffect(member,
                GEM_SKILL_AGILITY, itemId))));
            if (newAgility <= 0) newAgility = 1;
            // the values that need the weapon in use
            CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, charObj->equip.items[EquipSlots::SLOT_WEAPON]);
            if (weapon != nullptr && weapon->mBits != 0) {
                CItemBoxWeaponRec weaponStats = BuildWeaponRec(weapon->mWord.mId);
                s16 oldStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)oldEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, 0))));
                s16 newStrength = (0.01f * ((100.0f + (f32)rateBonus->str + (f32)newEquipBonus) *
                    (f32)(totalStats->str + GetGemEffect(member, GEM_SKILL_STRENGTH, itemId))));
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
            // all greyed
            GXColorS10 labelBlack = itemBoxInfo_captionOffBlack;
            GXColorS10 labelWhite = itemBoxInfo_captionOffWhite;
            GXColorS10 valueBlack = itemBoxInfo_itemValueOffBlack;
            GXColorS10 valueWhite = itemBoxInfo_itemValueOffWhite;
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
        // Nothing to compare: no values.
        GXColorS10 labelBlack = itemBoxInfo_captionOffBlack;
        GXColorS10 labelWhite = itemBoxInfo_captionOffWhite;
        GXColorS10 valueBlack = itemBoxInfo_itemValueOffBlack;
        GXColorS10 valueWhite = itemBoxInfo_itemValueOffWhite;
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

    // ---- the skills of the eight gem slots, now and with the new item ----
    CItemBoxInfo2Entry oldGems[8];
    u8 oldGemNum = 0;
    CItemBoxInfo2Entry newGems[8];
    u8 newGemNum = 0;

    // weapon slot
    {
        s16 weaponId = charObj->equip.items[EquipSlots::SLOT_WEAPON];
        s16 headId = charObj->equip.items[EquipSlots::SLOT_HEAD];
        s16 bodyId = charObj->equip.items[EquipSlots::SLOT_BODY];
        s16 armId = charObj->equip.items[EquipSlots::SLOT_ARM];
        s16 waistId = charObj->equip.items[EquipSlots::SLOT_WAIST];
        s16 leggId = charObj->equip.items[EquipSlots::SLOT_LEGG];
        CItemData* weapon = CItemBlock::getKindItem(ITEM_KIND_WEAPON, weaponId);
        CItemData* items[5];
        items[0] = CItemBlock::getKindItem(ITEM_KIND_HEAD, headId);
        items[1] = CItemBlock::getKindItem(ITEM_KIND_BODY, bodyId);
        items[2] = CItemBlock::getKindItem(ITEM_KIND_ARM, armId);
        items[3] = CItemBlock::getKindItem(ITEM_KIND_WAIST, waistId);
        items[4] = CItemBlock::getKindItem(ITEM_KIND_LEGG, leggId);
        if (weapon != nullptr) {
            u8 cnt = weapon->getImpl()->getSlotNum(weapon);
            for (u8 i = 0; i < 3; i++) {
                CItemBoxInfo2Entry slotEntry;
                if (i < cnt) {
                    CItemRec* e = weapon->getImpl()->getSlotGem(weapon, i);
                    if (e != nullptr) {
                        slotEntry = CItemBoxInfo2Entry(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                    }
                }
                oldGems[oldGemNum++] = slotEntry;
                if (type != ITEM_KIND_WEAPON) {
                    newGems[newGemNum++] = slotEntry;
                }
            }
        }
        // weapon: its gem slots, or blanks without a candidate
        if (type == ITEM_KIND_WEAPON) {
        if (canEquip != 0) {
            u8 cnt = BdatGetU8Direct(::cf::CfBdat::getItmWpnList(), "jwl_slot", BdatGetItemId(itemId));
            for (u8 i = 0; i < 3; i++) {
                CItemBoxInfo2Entry slotEntry;
                if (i < cnt) {
                    char buf[0x20];
                    sprintf(buf, "jwl_skill%d", i + 1);
                    u16 gemId = BdatGetU16Direct(::cf::CfBdat::getItmWpnList(), buf, BdatGetItemId(itemId));
                    u16 skillId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", gemId);
                    u8 percent = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemId);
                    u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", gemId);
                    if (gemId != 0) {
                        slotEntry = CItemBoxInfo2Entry(skillId, percent, rank);
                    }
                }
                newGems[newGemNum++] = slotEntry;
            }
        } else {
            newGems[newGemNum++] = CItemBoxInfo2Entry();
            newGems[newGemNum++] = CItemBoxInfo2Entry();
            newGems[newGemNum++] = CItemBoxInfo2Entry();
        }
        }
        // armor slots
        {
            u8 slotKinds[5] = { ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG };
            for (u8 i = 0; i < 5; i++) {
                CItemBoxInfo2Entry slotEntry;
                CItemData* item = items[i];
                if (item != nullptr) {
                    if ((u8)item->getImpl()->getSlotNum(item) != 0) {
                        CItemRec* e = item->getImpl()->getSlotGem(item, 0);
                        if (e != nullptr) {
                            slotEntry = CItemBoxInfo2Entry(e->mSlot.mId, (s16)e->mWord.mValue, e->mWord.mRank);
                        }
                    }
                }
                oldGems[oldGemNum++] = slotEntry;
                if (type != slotKinds[i]) {
                    newGems[newGemNum++] = slotEntry;
                }
                if (type == slotKinds[i]) {
                    CItemBoxInfo2Entry added;
                    if (canEquip != 0) {
                        if (BdatGetU8Direct(::cf::CfBdat::getItmEquipList(), "jwl_slot", BdatGetItemId(itemId)) != 0) {
                            u16 gemId = BdatGetU16Direct(::cf::CfBdat::getItmEquipList(), "jwl_skill1", BdatGetItemId(itemId));
                            u16 skillId = BdatGetU16Direct(::cf::CfBdat::spItmItemListFileData, "itemID", gemId);
                            u8 percent = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemId);
                            u8 rank = BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "rankType", gemId);
                            if (gemId != 0) {
                                added = CItemBoxInfo2Entry(skillId, percent, rank);
                            }
                        }
                    }
                    newGems[newGemNum++] = added;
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
            u16 id = oldGems[i].skillId;
            u32 val = oldGems[i].value;
            u8 rank = oldGems[i].rank;
            if (id == 0) {
                oldIds[oldCount] = id;
                oldValues[oldCount] = val;
                oldRanks[oldCount] = rank;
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
                            oldRanks[oldCount] = rank;
                            oldCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    oldIds[oldCount] = id;
                    oldValues[oldCount] = val;
                    oldRanks[oldCount] = rank;
                    oldCount++;
                }
            }
        }
        // The same for the new ones.
        u8 newCount = 0;
        for (u8 i = 0; i < 8; i++) {
            u16 id = newGems[i].skillId;
            u32 val = newGems[i].value;
            u8 rank = newGems[i].rank;
            if (id == 0) {
                newIds[newCount] = id;
                newValues[newCount] = val;
                newRanks[newCount] = rank;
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
                            newRanks[newCount] = rank;
                            newCount++;
                            break;
                        }
                    }
                }
                if (!found) {
                    newIds[newCount] = id;
                    newValues[newCount] = val;
                    newRanks[newCount] = rank;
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

        // 1 for a skill that is new or better, 2 for one that is worse.
        u8 changes[8] = {0};
        for (u8 i = 0; i < 8; i++) {
            u16 compareId = newIds[i];
            s32 compareValue = (s32)newValues[i];
            if (compareId == 0) continue;
            if (BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", compareId) != 0) {
                u8 done = 0;
                for (u8 j = 0; j < 8; j++) {
                    s32 listValue = oldValues[j];
                    if (compareId == oldIds[j]) {
                        if (compareValue > listValue) changes[i] = 1;
                        else if (compareValue < listValue) changes[i] = 2;
                        done = 1;
                        break;
                    }
                }
                if (!done) changes[i] = 1;
            } else {
                u8 done = 0;
                s32 listValue = oldValues[i];
                if (compareId == oldIds[i]) {
                    if (compareValue > listValue) changes[i] = 1;
                    else if (compareValue < listValue) changes[i] = 2;
                    done = 1;
                }
                if (!done) changes[i] = 1;
            }
        }
        // A skill that adds up is shown once.
        for (u8 i = 0; i < 8; i++) {
            u16 dupId = newIds[i];
            if (dupId != 0 && BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "accum", dupId) != 0) {
                for (u8 j = i + 1; j < 8; j++) {
                    if (dupId == newIds[j]) newIds[j] = 0;
                }
            }
        }

        // Empties the eight rows.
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
            u8 rank = newRanks[i];
            u8 change = changes[i];
            if (id == 0) continue;
            sprintf(labelName, "txt_para7%02d", row * 2 + 0x13);
            sprintf(valueName, "txt_value7%02d", row + 0x10);
            nw4r::lyt::Pane* labelPane = mpLayout->GetRootPane()->FindPaneByName(labelName, true);
            nw4r::math::VEC3 quad = ScalePaneWorldPos(labelPane, root, layoutRoot);
            u8 idx = 0.5f * (f32)row;
            if ((row % 2) != 0) idx += 4;
            mPage.SetSkillId((u8)idx, id);
            mPage.SetKind((u8)idx, ITEM_KIND_GEM);
            mPage.SetRank((u8)idx, rank);
            if ((u8)idx < 12) {
                mPage.mValues[(u8)idx] = (s16)val;
            }
            mPage.SetPos((u8)idx, quad);
            LayoutSetTextBoxFmtValue(mpLayout, labelName, BdatGetStrDirect(::cf::CfBdat::spBtlSkillListFileData, "name", id), nullptr);
            if (val == 0) {
                LayoutSetTextBoxFmtValue(mpLayout, valueName, "", nullptr);
            } else {
                u8 rvs = BdatGetU8Direct(::cf::CfBdat::spBtlSkillListFileData, "rvs_type", id);
                if (rvs != CItemBoxGemRec::VALUE_NONE) {
                    if (rvs >= CItemBoxGemRec::VALUE_PERCENT && rvs <= CItemBoxGemRec::VALUE_PERCENT_2) {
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
                labelBlack = itemBoxInfo_captionOffBlack;
                labelWhite = itemBoxInfo_captionOffWhite;
                valueBlack = itemBoxInfo_itemValueOffBlack;
                valueWhite = itemBoxInfo_itemValueOffWhite;
            }
            PaneSetTevColors(mpLayout->GetRootPane()->FindPaneByName(labelName, true), &labelBlack, &labelWhite);
            PaneSetTevColors(mpLayout->GetRootPane()->FindPaneByName(valueName, true), &valueBlack, &valueWhite);
            row++;
        }
    }
}

CItemBoxInfo2Entry::CItemBoxInfo2Entry(u16 id, u32 v, u8 skillRank) {
    skillId = id;
    value = v;
    rank = skillRank;
}

s32 CItemBoxInfo2::CalcDamageLow(u16 member, s32 damage, u16 itemId) {
    s32 prod = damage * (GetGemEffect(member, GEM_SKILL_DAMAGE_LOW, itemId) + GetWeaponDamageBonus(member) + 0x64);
    return 0.01f * prod;
}

s32 CItemBoxInfo2::CalcDamageHigh(u16 member, s32 damage, u16 itemId) {
    s32 prod = (GetGemEffect(member, GEM_SKILL_DAMAGE_HIGH, itemId) + GetWeaponDamageBonus(member) + 0x64) * damage;
    return 0.01f * prod;
}

// GetSkillBonus of SKILL_WEAPON_DAMAGE_UP.
u32 CItemBoxInfo2::GetWeaponDamageBonus(u32 member) {
    cf::CActorParamSkillTable* skills = &cf::CtrlObjectParamWork::getCharEntry((u8)member)->mSkillTable;
    if (skills->TestBit(cf::SKILL_WEAPON_DAMAGE_UP) != 0) {
        return skills->SumValues(cf::SKILL_WEAPON_DAMAGE_UP);
    }
    return 0;
}
// As CItemBoxInfo::GetGemEffect, but the candidate is only an item id: its fixed gems come
// from the item table.
s32 CItemBoxInfo2::GetGemEffect(u16 pcId, u32 skillId, u16 itemId) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcId);
    BdatHeader* newTable = LookupItemTypeTable(itemId);
    u16 newId = BdatGetItemId(itemId);
    u8 newKind = (u8)BdatGetItemType(itemId);
    s16 itemIndices[6];
    itemIndices[0] = lookup->equip.items[EquipSlots::SLOT_WEAPON];
    itemIndices[1] = lookup->equip.items[EquipSlots::SLOT_HEAD];
    itemIndices[2] = lookup->equip.items[EquipSlots::SLOT_BODY];
    itemIndices[3] = lookup->equip.items[EquipSlots::SLOT_ARM];
    itemIndices[4] = lookup->equip.items[EquipSlots::SLOT_WAIST];
    itemIndices[5] = lookup->equip.items[EquipSlots::SLOT_LEGG];
    u8 kinds[6] = {
        ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
    };
    u32 result = 0;
    for (u32 slot = 0; slot < 6; slot++) {
        s16 id = itemIndices[(u8)slot];
        char buf[0x20];
        if (id != -1) {
            u8 kind = kinds[(u8)slot];
            CItemData* item = CItemBlock::getKindItem(kind, id);
            if (itemId != 0 && kind == newKind) {
                // The candidate's fixed gems.
                u8 count = BdatGetU8Direct(newTable, "jwl_slot", (u16)newId);
                for (u8 j = 0; (u8)j < count; j++) {
                    sprintf(buf, "jwl_skill%d", (u8)j + 1);
                    u16 gemIndex = BdatGetU16Direct(newTable, buf, newId);
                    if (gemIndex != 0) {
                        u16 gemSkillId = BdatGetItemId(gemIndex);
                        if (skillId == gemSkillId) {
                            result += BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemIndex);
                        }
                    }
                }
            } else if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                u8 count = inst->getSlotNum(item);
                for (u8 j = 0; (u8)j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 gemIndex = inst2->getSlotGemId(item, (u8)j);
                    if (gemIndex != -1) {
                        CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                        if (gem != nullptr && gem->mBits != 0) {
                            CItemImpl* inst3 = gem->getImpl();
                            u16 gemSkillId = (u16)inst3->getSkillId(gem);
                            if (skillId == gemSkillId) {
                                CItemImpl* inst4 = gem->getImpl();
                                result += inst4->getSkillValue(gem);
                            }
                        }
                    } else {
                        CItemImpl* inst5 = item->getImpl();
                        CItemRec* fixedGem = inst5->getSlotGem(item, (u8)j);
                        if (fixedGem != nullptr) {
                            if (skillId == fixedGem->mSlot.mId) {
                                result += (s16)fixedGem->mWord.mValue;
                            }
                        }
                    }
                }
            }
        } else {
            if (itemId != 0 && kinds[(u8)slot] == newKind) {
                // The candidate's fixed gems.
                u8 count = BdatGetU8Direct(newTable, "jwl_slot", (u16)newId);
                for (u8 j = 0; (u8)j < count; j++) {
                    sprintf(buf, "jwl_skill%d", (u8)j + 1);
                    u16 gemIndex = BdatGetU16Direct(newTable, buf, newId);
                    if (gemIndex != 0) {
                        if (skillId == BdatGetItemId(gemIndex)) {
                            result += BdatGetU8Direct(::cf::CfBdat::spItmItemListFileData, "percent", gemIndex);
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
    cf::CActorParamSkillTable* skills;
    u32 result = 0;
    skills = &cf::CtrlObjectParamWork::getCharEntry(member)->mSkillTable;
    if (skills->TestBit(skillId) != 0) {
        result = skills->SumValues(skillId);
    }
    return result;
}
u32 CItemBoxInfo2::CanWearArmour(u32 member, u16 itemId) {
    if (member == 0 || itemId == 0) return 0;
    char buf[0x20];
    sprintf(buf, "pc%d", member);
    BdatHeader* armourList = ::cf::CfBdat::spItmEquipListFileData;
    return BdatGetU8Direct(armourList, buf, BdatGetItemId(itemId)) != 0;
}
// What the armour takes off the agility, with the new item in place of the one of its kind.
u32 CItemBoxInfo2::SumArmorWeight(u16 member, u16 itemId) {
    if (member == 0) return 0;
    BdatHeader* armourList = ::cf::CfBdat::spItmEquipListFileData;
    u16 newType = itemId ? (u16)BdatGetItemType(itemId) : (u16)0;
    u16 newId = itemId ? (u16)BdatGetItemId(itemId) : (u16)0;
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(member);
    u32 result = 0;
    for (u32 i = ITEM_KIND_HEAD; i <= ITEM_KIND_LEGG; i++) {
        u8 kind = (u8)i;
        if (kind == newType) continue;
        s16 itemIndex = -1;
        switch (kind) {
            case ITEM_KIND_HEAD: itemIndex = lookup->equip.items[EquipSlots::SLOT_HEAD]; break;
            case ITEM_KIND_BODY: itemIndex = lookup->equip.items[EquipSlots::SLOT_BODY]; break;
            case ITEM_KIND_ARM: itemIndex = lookup->equip.items[EquipSlots::SLOT_ARM]; break;
            case ITEM_KIND_WAIST: itemIndex = lookup->equip.items[EquipSlots::SLOT_WAIST]; break;
            case ITEM_KIND_LEGG: itemIndex = lookup->equip.items[EquipSlots::SLOT_LEGG]; break;
        }
        if (itemIndex == -1) continue;
        CItemData* item = CItemBlock::getKindItem((u8)i, itemIndex);
        if (item == nullptr) continue;
        if (item->mBits == 0) continue;
        result += BdatGetU8Direct(armourList, "eva_rate", BdatGetItemId(item->mWord.mId));
    }
    if (itemId != 0) {
        result += BdatGetU8Direct(armourList, "eva_rate", newId);
    }
    return result;
}
// Whether the member's equipment, with the new item put on, holds no gem at all.
bool CItemBoxInfo2::HasNoGem(u16 pcId, u16 itemId) {
    cf::CtrlObjectParamEntry* lookup = cf::CtrlObjectParamWork::getCharEntry(pcId);
    BdatHeader* newTable = LookupItemTypeTable(itemId);
    u16 newId = BdatGetItemId(itemId);
    u8 newKind = BdatGetItemType(itemId);
    s16 itemIndices[6];
    itemIndices[0] = lookup->equip.items[EquipSlots::SLOT_WEAPON];
    itemIndices[1] = lookup->equip.items[EquipSlots::SLOT_HEAD];
    itemIndices[2] = lookup->equip.items[EquipSlots::SLOT_BODY];
    itemIndices[3] = lookup->equip.items[EquipSlots::SLOT_ARM];
    itemIndices[4] = lookup->equip.items[EquipSlots::SLOT_WAIST];
    itemIndices[5] = lookup->equip.items[EquipSlots::SLOT_LEGG];
    u8 kinds[6] = {
        ITEM_KIND_WEAPON, ITEM_KIND_HEAD, ITEM_KIND_BODY, ITEM_KIND_ARM, ITEM_KIND_WAIST, ITEM_KIND_LEGG
    };
    for (u8 i = 0; i < 6; i++) {
        u8 count;
        char buf[0x20];
        if (itemIndices[i] != -1) {
            u8 kind = kinds[i];
            CItemData* item = CItemBlock::getKindItem(kind, itemIndices[i]);
            if (itemId != 0 && kind == newKind) {
                count = BdatGetU8Direct(newTable, "jwl_slot", newId);
                for (u8 j = 0; j < count; j++) {
                    sprintf(buf, "jwl_skill%d", j + 1);
                    if (BdatGetU16Direct(newTable, buf, newId) != 0) return false;
                }
            } else if (item != nullptr && item->mBits != 0) {
                CItemImpl* inst = item->getImpl();
                count = inst->getSlotNum(item);
                for (u8 j = 0; j < count; j++) {
                    CItemImpl* inst2 = item->getImpl();
                    s16 gemIndex = inst2->getSlotGemId(item, j);
                    if (gemIndex != -1) {
                        CItemData* gem = CItemBlock::getKindItem(ITEM_KIND_GEM, gemIndex);
                        if (gem != nullptr && gem->mBits != 0) return false;
                    } else {
                        CItemImpl* inst3 = item->getImpl();
                        CItemRec* fixedGem = inst3->getSlotGem(item, j);
                        if (fixedGem != nullptr && fixedGem->mSlot.mId != 0) return false;
                    }
                }
            }
        } else {
            if (itemId != 0 && kinds[i] == newKind) {
                count = BdatGetU8Direct(newTable, "jwl_slot", newId);
                for (u8 j = 0; j < count; j++) {
                    sprintf(buf, "jwl_skill%d", j + 1);
                    if (BdatGetU16Direct(newTable, buf, newId) != 0) return false;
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
            u8 race = (u8)getNpcRace(mNpcId);
            char* s;
            if (race == 0) {
                s = BdatGetStrByTableKey("MNU_relate", "name", 0x24);
            } else {
                s = BdatGetStrByTableKey("MNU_relate", "name", race + 0x1F);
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

        // Take the colours of the layout; the rows are tinted with them later.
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

        nw4r::lyt::Pane* captionPane = mpLayout->GetRootPane()->FindPaneByName("txt_para01", true);
        GXColorS10 captionBlack = PaneGetTevColor(captionPane, 0);
        itemBoxInfo_captionBlack = captionBlack;
        GXColorS10 captionWhite = PaneGetTevColor(captionPane, 1);
        itemBoxInfo_captionWhite = captionWhite;
        itemBoxInfo_captionOffBlack.a = itemBoxInfo_captionBlack.a;
        itemBoxInfo_captionOffWhite.a = itemBoxInfo_captionWhite.a;

        nw4r::lyt::Pane* itemValuePane = mpLayout->GetRootPane()->FindPaneByName("txt_value02", true);
        GXColorS10 itemValueBlack = PaneGetTevColor(itemValuePane, 0);
        itemBoxInfo_itemValueBlack = itemValueBlack;
        GXColorS10 itemValueWhite = PaneGetTevColor(itemValuePane, 1);
        itemBoxInfo_itemValueWhite = itemValueWhite;
        itemBoxInfo_itemValueOffBlack.a = itemBoxInfo_itemValueBlack.a;
        itemBoxInfo_itemValueOffWhite.a = itemBoxInfo_itemValueWhite.a;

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

        nw4r::lyt::Pane* statRoot = mpLayout->GetRootPane();
        mHpValue = statRoot->FindPaneByName("txt_value703", true);
        mHpLabel = statRoot->FindPaneByName("txt_para703", true);
        mMaxHpValue = statRoot->FindPaneByName("txt_value704", true);
        mHpSeparator = statRoot->FindPaneByName("txt_para704", true);
        mStrengthValue = statRoot->FindPaneByName("txt_value705", true);
        mStrengthLabel = statRoot->FindPaneByName("txt_para705", true);
        mAgilityValue = statRoot->FindPaneByName("txt_value708", true);
        mAgilityLabel = statRoot->FindPaneByName("txt_para708", true);
        mEtherValue = statRoot->FindPaneByName("txt_value710", true);
        mEtherLabel = statRoot->FindPaneByName("txt_para710", true);
        mAttackValue = statRoot->FindPaneByName("txt_value706", true);
        mAttackLabel = statRoot->FindPaneByName("txt_para706", true);
        mDefenseValue = statRoot->FindPaneByName("txt_value712", true);
        mDefenseLabel = statRoot->FindPaneByName("txt_para713", true);
        mEtherDefenseValue = statRoot->FindPaneByName("txt_value714", true);
        mEtherDefenseLabel = statRoot->FindPaneByName("txt_para716", true);
        mCritRateValue = statRoot->FindPaneByName("txt_value709", true);
        mCritRateLabel = statRoot->FindPaneByName("txt_para709", true);
        mGuardRateValue = statRoot->FindPaneByName("txt_value715", true);
        mGuardRateLabel = statRoot->FindPaneByName("txt_para717", true);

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

