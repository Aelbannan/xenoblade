
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/device/CDeviceSC.hpp" // CDeviceSC::getLanguage
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <algorithm>
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"

CItemBlock* spItemBlock;

// The tables stand where their first users need them: that gives the order of .data and .sdata.
const char* sNameColumn = "name";
const char* sQuestNameColumn = "qst_name";

// The super rare list is tried first and the normal one last. When a whole party of enemies is beaten the chance of the
// super rare list is three times as high and the rare one, where there is one, is certain.
s32 rollEnemyDrop(u32 row, u32 isParty) {
    s32 sum1 = 0;
    for (s32 i = 0; i < 3; i++) {
        if (cf::CfGameManager::playerHasSkillId(i, cf::SKILL_RARE_DROP_RATE_UP) != 0) {
            sum1 += cf::CfGameManager::sumPlayerSkillValues(i, cf::SKILL_RARE_DROP_RATE_UP);
        }
    }
    s32 sum2 = 0;
    for (s32 i = 0; i < 3; i++) {
        if (cf::CfGameManager::playerHasSkillId(i, cf::SKILL_SUPER_RARE_DROP_RATE_UP) != 0) {
            sum2 += cf::CfGameManager::sumPlayerSkillValues(i, cf::SKILL_SUPER_RARE_DROP_RATE_UP);
        }
    }
    BdatHeader* handle = ::cf::CfBdat::spCurBtlEneListFileData;
    s32 weights[4];
    u16 entries[4];
    BdatValue normal;
    BdatValue rare;
    BdatValue superRare;
    BdatValue normalRate;
    BdatValue rareRate;
    BdatValue superRareRate;
    normal = getBdatStringColumnValue(handle, "drop_nml", row);
    entries[1] = (u16)normal.b;
    rare = getBdatStringColumnValue(handle, "drop_rar", row);
    entries[2] = (u16)rare.b;
    superRare = getBdatStringColumnValue(handle, "drop_spr", row);
    entries[3] = (u16)superRare.b;
    entries[0] = 0;
    normalRate = getBdatStringColumnValue(handle, "drop_nml_per", row);
    weights[1] = normalRate.b;
    rareRate = getBdatStringColumnValue(handle, "drop_rar_per", row);
    weights[2] = rareRate.b;
    superRareRate = getBdatStringColumnValue(handle, "drop_spr_per", row);
    weights[3] = superRareRate.b;
    if (isParty != 0) {
        weights[3] = weights[3] * 3;
        if (weights[2] != 0) weights[2] = 100;
    }
    if (weights[2] != 0) weights[2] += sum1;
    if (weights[3] != 0) weights[3] += sum2;
    for (s32 i = 3; i > 0; i--) {
        if (ml::math::mtRand(100) < weights[i]) {
            // A conditional expression changes the code.
            s32 res = 0;
            if (entries[i] != 0) {
                res = i;
            }
            return res;
        }
    }
    return 0;
}

// The skill ids go in hundreds: the group is 1 to 4, 0 for no skill. The equipment and the crystals keep it beside the id,
// nothing reads it. name-guess
int getSkillIdGroup(u16 skillId) {
    int result = 0;
    if (skillId == 0) {
        result = 0;
    } else if (skillId <= 100) {
        result = 1;
    } else if (skillId <= 200) {
        result = 2;
    } else if (skillId <= 300) {
        result = 3;
    } else if (skillId <= 400) {
        result = 4;
    }
    return result;
}

// Makes this a gem with the skill `skillId` of the rank `rank`. The value is that of the item list, or else a random one
// between those of the skill for this rank.
void CItemRec::packFromBdat(u32 itemId, u16 skillId, u32 enabled, u32 rank) {
    CItemRec* rec = this;
    if (skillId == 0) {
        memset(rec, 0, 8);
        return;
    }
    rec->mWord.mId = itemId;
    rec->mSlot.mId = skillId;
    rec->mSlot.mGroup = getSkillIdGroup(skillId);
    rec->mWord.mRank = rank;
    rec->mSlot.mEnabled = enabled;

    BdatHeader* skillTable = ::cf::CfBdat::spBtlSkillListFileData;
    u32 val = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "percent", itemId).b;
    if (val == 0) {
        u8 lo = getBdatStringColumnValue(skillTable, sSkillLowerColumns[rec->mWord.mRank], skillId).b;
        u8 hi = getBdatStringColumnValue(skillTable, sSkillUpperColumns[rec->mWord.mRank], skillId).b;
        val = (u32)ml::math::mtRand(lo, hi + 1);
    }
    rec->mWord.mValue = val;
    rec->mWord.mRate = getBdatStringColumnValue(skillTable, sSkillPercentColumns[rec->mWord.mRank], skillId).b;
}

const char* sSkillLowerColumns[7] = {"", "lower_E", "lower_D", "lower_C", "lower_B", "lower_A", "lower_S"};
const char* sSkillUpperColumns[7] = {"", "upper_E", "upper_D", "upper_C", "upper_B", "upper_A", "upper_S"};
const char* sSkillPercentColumns[7] = {"", "percent_E", "percent_D", "percent_C", "percent_B", "percent_A", "percent_S"};
CItemSkillValueRange sSkillValueRanges[4] = {{20, 30}, {32, 40}, {80, 90}, {92, 99}};
char* sGemColumn = "jwl_skill1";

// name-guess, stripped. Evidence: its two names stand in the string pool in front of those of the functions below.
void CItem_lookupItemIdColumns(BdatHeader* h, u32 row) {
    getBdatStringColumnValue(h, "itemID", row);
    getBdatStringColumnValue(h, "rankType", row);
}

// Row of an item in the table of its kind (0 for no item) and its rank.
static inline u16 CItem_itemRowOf(u32 id) {
    BdatHeader* h = ::cf::CfBdat::spItmItemListFileData;
    if (id != 0) {
        return getBdatStringColumnValue(h, "itemID", id).h;
    }
    return 0;
}

static inline u8 CItem_rankTypeOf(u32 id) {
    return getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "rankType", id).b;
}

// Sets the number of gem slots to that of the list the item comes from. Only weapons and armour have any.
void CItemData::reCount() {
    mCount = 0;
    if (mWord.mId != 0) {
        u32 cat = mWord.mKind;
        BdatHeader* h = nullptr;
        if (cat == ITEM_KIND_WEAPON) {
            h = ::cf::CfBdat::spItmWpnListFileData;
        } else {
            bool b = ITEM_KIND_HEAD <= cat && cat <= ITEM_KIND_LEGG;
            if (b) {
                h = ::cf::CfBdat::spItmEquipListFileData;
            }
        }
        if (h != nullptr) {
            BdatValue val = getBdatStringColumnValue(h, "jwl_slot",
                                               mWord.mRow);
            mCount = val.b;
        }
    }
}

// The gem in the slot `idx`, nullptr for an empty one. A slot that is not there counts as the gem 0.
CItemData* CItemData::slotRec(s32 idx) {
    CItemData* item = this;
    s16 v;
    CItemData* rec = nullptr;
    v = 0;
    if (idx < item->mCount) {
        v = item->mEntries[idx];
    }
    if (v != -1) {
        rec = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
        if (rec->mBits == 0) rec = nullptr;
    }
    return rec;
}

// Whether the item, whose kind was read already, has the kind `k` and the state `st`.
static inline bool CItem_isKindState(u32 kind, const CItemData* item, u32 k, u32 st) {
    bool r = false;
    if (kind == k && item->mAttr.mState == st) r = true;
    return r;
}

cf::ItemImpl* CItemData::getImpl() const {
    static cf::ItemDummyImpl sDummy;
    static cf::ItemConsImpl sCons;
    static cf::ItemEquipImpl sEquip;
    static cf::ItemCrystalImpl sCrystal;
    static cf::ItemDropCrystalImpl sDropCrystal;
    static cf::ItemPurifyCrystalImpl sPurifyCrystal;
    static cf::ItemKessyouImpl sKessyou;
    static cf::ItemPurifyKessyouImpl sPurifyKessyou;
    static cf::ItemImpl* sTable[15] = {
        &sDummy, &sCons, &sEquip, &sKessyou, &sEquip,
        &sEquip, &sEquip, &sEquip, &sEquip, &sCrystal,
        &sCons, &sCons, &sCons, &sCons, &sDropCrystal,
    };
    u16 kind = mWord.mKind;
    if (CItem_isKindState(kind, this, ITEM_KIND_CRYSTAL, ITEM_STATE_DROP)) return &sDropCrystal;
    if (CItem_isKindState(kind, this, ITEM_KIND_CRYSTAL, ITEM_STATE_MADE)) return &sPurifyCrystal;
    if (CItem_isKindState(kind, this, ITEM_KIND_GEM, ITEM_STATE_MADE)) return &sPurifyKessyou;
    return sTable[kind];
}

u32 cf::ItemImpl::getRank(CItemData* item) { return item->mWord.mRank; }

void cf::ItemImpl::setRank(CItemData* item, u32 rank) {
    item->mWord.mRank = rank;
}

// A column of the item's row in the table of its kind.
u32 CItemData::lookupBdatCol(const char* colName) {
    u16 kind, row;
    BdatHeader* h = getItemKindBdat(mBits >> 20, &kind, &row);
    return getBdatStringColumnValue(h, colName, (mBits >> 5) & 0x7FF).w;
}

const char* cf::ItemDummyImpl::getName(CItemData* item) {
    return "";
}

const char* cf::ItemDummyImpl::getQuestName(CItemData* item) { return ""; }

const char* cf::ItemConsImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sNameColumn;
    u16 a, b;
    BdatHeader* h = getItemKindBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Name of a quest item, "" for none. mBits is read again after the call.
const char* cf::ItemConsImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sQuestNameColumn;
    u16 a, b;
    BdatHeader* h = getItemKindBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// The same as ItemConsImpl::getName.
const char* cf::ItemEquipImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sNameColumn;
    u16 a, b;
    BdatHeader* h = getItemKindBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Of the equipment only weapons have a quest name.
const char* cf::ItemEquipImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* result;
    if (((v >> 16) & 0xF) == ITEM_KIND_WEAPON) {
        const char* col = sQuestNameColumn;
        u16 kind, row;
        BdatHeader* h = getItemKindBdat(v >> 20, &row, &kind);
        u32 bits = rec->mBits;
        const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
        result = "";
        if (s) result = s;
    } else {
        result = "";
    }
    return result;
}

// The name of a crystal, put together by buildCrystalName from its rank, element, enemy and skill.
const char* cf::ItemCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 element = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec), (u16)enemyId, element, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

u32 cf::ItemImpl::getEnemyId(CItemData* item) { return 0; }

u32 cf::ItemImpl::isCylinder(CItemData* item) { return 0; }

u32 cf::ItemImpl::getSlotSkillId(CItemData* item, u32 idx) { return 0; }

// The same name for quests.
const char* cf::ItemCrystalImpl::getQuestName(CItemData* item) { return getName(item); }

// The same as ItemCrystalImpl::getName, with a buffer of its own.
const char* cf::ItemDropCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 element = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec),
                  (u16)enemyId, element, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

const char* cf::ItemPurifyCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 element = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec),
                  (u16)enemyId, element, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

// The same as ItemConsImpl::getName.
const char* cf::ItemKessyouImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sNameColumn;
    u16 a, b;
    BdatHeader* h = getItemKindBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// The same as ItemConsImpl::getQuestName.
const char* cf::ItemKessyouImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sQuestNameColumn;
    u16 a, b;
    BdatHeader* h = getItemKindBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// name-guess (inferred inlines): per-category id and rank of an item from the
// item master table; row 0 is "no item".
static inline u16 CItem_getMasterItemId(u32 row) {
    BdatHeader* items = ::cf::CfBdat::spItmItemListFileData;
    if (row != 0) {
        return getBdatStringColumnValue(items, "itemID", row).h;
    }
    return 0;
}
static inline u8 CItem_getMasterRank(u32 row) {
    return getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "rankType", row).b;
}

// Empties the gem slots of a weapon or a piece of armour and fills them with the gems of the item list: "jwl_skill1" to
// "jwl_skill3" of a weapon, one of a piece of armour.
void cf::ItemEquipImpl::setup(CItemData* item) {
    for (u16 i = 0; i < ARRAY_SIZE(item->mEntries); i++) {
        item->mEntries[i] = -1;
    }
    item->reCount();
    if (item->mWord.mId != 0) {
        s32 idx = strlen(sGemColumn) - 1;
        u32 kind = item->mWord.mKind;
        u32 row = item->mWord.mRow;
        s32 bound = 0;
        BdatHeader* handle = nullptr;
        if (kind == ITEM_KIND_WEAPON) {
            handle = ::cf::CfBdat::spItmWpnListFileData;
            bound = 3;
        } else {
            bool isArmor = ITEM_KIND_HEAD <= kind && kind <= ITEM_KIND_LEGG;
            if (isArmor) {
                handle = ::cf::CfBdat::spItmEquipListFileData;
                bound = 1;
            }
        }
        if (bound != 0) {
            for (s32 i = 0; i < bound; i++) {
                char* col = sGemColumn;
                col[idx] = '1' + i;
                BdatValue t = getBdatStringColumnValue(handle, col, row);
                if (t.h != 0) {
                    item->mGems[i].packFromBdat(t.h, CItem_getMasterItemId(t.h), 1, CItem_getMasterRank(t.h));
                }
            }
        }
    }
}

// A crystal of the item list: element and type stand there, the rank is drawn between two. It gets one to "skill_max" of
// the eight skills of its element, each with a random value. A crystal of type 2 has higher ones, and so has one in four.
void cf::ItemCrystalImpl::setup(CItemData* rec) {
    u16 skillIds[0x100];  // only the first 8 are used
    BdatValue crystalType;  // 0x20
    BdatValue element;  // 0x1c
    BdatValue lowRank;  // 0x18
    BdatValue highRank;  // 0x14
    BdatValue elementValue;  // 0x10
    BdatValue skillMax;  // 0x0c
    u16 kind;   // 0x0a
    u16 row;    // 0x08
    BdatHeader* handle = getItemKindBdat(rec->mBits >> 20, &kind, &row);
    crystalType = getBdatStringColumnValue(handle, "crs_type", row);
    u32 type = crystalType.b;
    rec->mCrystal.mCrystalType = (u8)type;
    element = getBdatStringColumnValue(handle, "atr_type", row);
    rec->mAttr.mAtr = element.b;
    lowRank = getBdatStringColumnValue(handle, "rank_type_low", row);
    u32 low = lowRank.b;
    highRank = getBdatStringColumnValue(handle, "rank_type_up", row);
    u32 high = highRank.b;
    u32 rank;
    if (low != high) {
        rank = (u16)ml::math::mtRand(low, high + 1);
    } else {
        rank = low;
    }
    rec->getImpl()->setRank(rec, (u16)rank);
    elementValue = getBdatStringColumnValue(handle, "atr_type", row);
    u32 elementId = elementValue.b;
    skillMax = getBdatStringColumnValue(handle, "skill_max", row);
    u32 skillNum = (u16)ml::math::mtRand(1, skillMax.b + 1);
    u32 idx = (type == 2) ? 2 : 0;
    if (ml::math::mtRand(100) < 25) idx++;
    u8 min = sSkillValueRanges[idx].min;
    u8 max = sSkillValueRanges[idx].max;
    s32 first = 0;
    s32 last = 0;
    // A switch changes the code.
    if (elementId == cf::ELEMENT_FIRE) {
        first = 1; last = 8;
    } else if (elementId == cf::ELEMENT_WATER) {
        first = 17; last = 24;
    } else if (elementId == cf::ELEMENT_ELECTRIC) {
        first = 33; last = 40;
    } else if (elementId == cf::ELEMENT_ICE) {
        first = 49; last = 56;
    } else if (elementId == cf::ELEMENT_WIND) {
        first = 65; last = 72;
    } else if (elementId == cf::ELEMENT_EARTH) {
        first = 81; last = 88;
    }
    s32 count = last - first;
    for (s32 i = 0; i <= count; i++) {
        skillIds[i] = (u16)(first + i);
    }
    for (s32 i = 0; i <= count; i++) {
        u32 a = ml::math::mtRand(count + 1);
        u32 b = ml::math::mtRand(count + 1);
        u16 swapped = skillIds[a];
        skillIds[a] = skillIds[b];
        skillIds[b] = swapped;
    }
    for (s32 i = 0; i < 4; i++) {
        if (i < (s32)skillNum) {
            u16 skillId = skillIds[i];
            u32 value = (min < max) ? (u32)ml::math::mtRand(min, max) : max;
            rec->getImpl()->setSlotSkill(rec, i, skillId);
            rec->getImpl()->setSlotSkillValue(rec, i, (u16)value);
        } else {
            rec->getImpl()->setSlotSkill(rec, i, 0);
            rec->getImpl()->setSlotSkillValue(rec, i, 0);
        }
    }
}

void cf::ItemImpl::setSlotSkill(CItemData* item, int idx, u16 id) {}

void cf::ItemImpl::setSlotSkillValue(CItemData* item, u32 idx, u16 value) {}

u8 cf::ItemCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// A crystal of the drop list: rank, element and two skills stand there, the values are random. The second skill gets half
// a value.
void cf::ItemDropCrystalImpl::setup(CItemData* rec) {
    u16 skillIds[2];
    u32 word = rec->mBits;
    BdatHeader* handle = ::cf::CfBdat::spItmDropCrystalListFileData;
    u32 row = (word >> 5) & 0x7FF;
    u32 n = rec->getImpl()->getEnemyId(rec);
    rec->mCrystal.mDropRow = 0;
    BdatValue rankColumn = getBdatStringColumnValue(handle, "rank", row);
    rec->getImpl()->setRank(rec, rankColumn.b);
    BdatValue cylinder = getBdatStringColumnValue(handle, "cylinder", row);
    rec->getImpl()->setCylinder(rec, cylinder.b);
    rec->mCrystal.mCrystalType = 1;
    BdatValue element = getBdatStringColumnValue(handle, "atr_type", row);
    rec->mAttr.mAtr = element.b;
    // Read again, the result is not used.
    getBdatStringColumnValue(handle, "atr_type", row);
    BdatValue skill1 = getBdatStringColumnValue(handle, "skill1", row);
    skillIds[0] = (u16)skill1.b;
    BdatValue skill2 = getBdatStringColumnValue(handle, "skill2", row);
    skillIds[1] = (u16)skill2.b;
    BdatValue named = getBdatStringColumnValue(::cf::CfBdat::spCurBtlEneListFileData, "named", (u16)n);
    // Row of sSkillValueRanges: 2 or 3 for a named enemy, else 0 or 1. From there on n is the maximum.
    n = named.b != 0 ? 2 : 0;
    if (ml::math::mtRand(100) < 25) n++;
    // skillIds[i] in place of the pointer changes the code.
    u16* skillId = skillIds;
    u8 min = sSkillValueRanges[n].min;
    n = sSkillValueRanges[n].max;
    for (s32 i = 0; i < 4; i++, skillId++) {
        // For i of 2 and 3 *skillId lies behind the array: retail tests it before i, and never uses it.
        if (*skillId != 0 && i < 2) {
            u16 value = (min < n) ? ml::math::mtRand(min, n) : n;
            rec->getImpl()->setSlotSkill(rec, i, *skillId);
            if (i == 1) {
                rec->getImpl()->setSlotSkillValue(rec, i, value / 2);
            } else {
                rec->getImpl()->setSlotSkillValue(rec, i, value);
            }
        } else {
            rec->getImpl()->setSlotSkill(rec, i, 0);
            rec->getImpl()->setSlotSkillValue(rec, i, 0);
        }
    }
}

void cf::ItemImpl::setCylinder(CItemData* item, u32 cylinder) {}

u8 cf::ItemDropCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// A crystal the player makes: a cylinder of rank 1 with the element of its skill, still without skills. The row of the
// skill stands in place of an enemy.
void cf::ItemPurifyCrystalImpl::setup(CItemData* rec) {
    u32 word = rec->mBits;
    BdatHeader* handle = ::cf::CfBdat::spBtlSkillListFileData;
    u32 skillId = (word >> 5) & 0x7FF;
    if (skillId == 0) skillId = 1;
    rec->mCrystal.mDropRow = 0;
    rec->getImpl()->setRank(rec, 1);
    rec->getImpl()->setCylinder(rec, 1);
    rec->mCrystal.mCrystalType = 1;
    BdatValue element = getBdatStringColumnValue(handle, "atr_type", (u16)skillId);
    rec->mAttr.mAtr = element.b;
    rec->mCylinder.mEnemyId = skillId;
    CItemSlotFlags* slots = rec->mCrystal.mSkills;
    for (int i = 0; i < 4; i++) {
        slots[i].mId = 0;
        slots[i].mGroup = getSkillIdGroup(0);
    }
}

u8 cf::ItemPurifyCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// The first skill also names the crystal and gives it its element.
void cf::ItemPurifyCrystalImpl::setSlotSkill(CItemData* obj, int index, u16 value) {
    if (value != 0 && index == 0) {
        obj->mWord.mId = value;
        obj->mWord.mRow = value;

        BdatValue element = getBdatStringColumnValue(::cf::CfBdat::spBtlSkillListFileData, "atr_type", value);
        obj->mAttr.mAtr = element.b;
    }

    CItemSlotFlags* slot = &obj->mCrystal.mSkills[index];
    slot->mId = value;
    slot->mGroup = getSkillIdGroup(value);
}

// A gem of the item list: skill and rank stand there.
void cf::ItemKessyouImpl::setup(CItemData* rec) {
    rec->mWord.mRow = CItem_itemRowOf(rec->mWord.mId);
    rec->getImpl()->setRank(rec, CItem_rankTypeOf(rec->mWord.mId));
    u32 itemId = rec->mWord.mId;
    if (itemId == 0) {
        memset(&rec->mBody, 0, 8);
    } else {
        rec->mGem.packFromBdat(itemId, CItem_itemRowOf(itemId), 0,
                              CItem_rankTypeOf(itemId));
    }
}

void cf::ItemPurifyKessyouImpl::setup(CItemData* obj) {
    if (obj->getRankBits() == 0) {
        obj->mWord.mRank = 1;
    }
    obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mRank);
}

void cf::ItemPurifyKessyouImpl::setRank(CItemData* obj, u32 rank) {
    obj->mWord.mRank = rank;
    return obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mRank);
}

void cf::ItemPurifyKessyouImpl::setSkillId(CItemData* obj, u16 id) {
    obj->mWord.mRow = id;
    return obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mRank);
}

// Bytes of a record of this kind in the item block.
int getItemKindSize(u32 kind) {
    int type;
    switch ((u16)kind) {
        case ITEM_KIND_NONE: type = 0; break;
        case ITEM_KIND_WEAPON: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST:
        case ITEM_KIND_LEGG: type = 2; break;
        case ITEM_KIND_CRYSTAL: type = 3; break;
        case ITEM_KIND_GEM: type = 4; break;
        default: type = 1; break;
    }
    int size = 8;
    if (type == 1) return 8;
    switch (type) {
    case 2: size = 52; break;
    case 3: size = 28; break;
    case 4: size = 16; break;
    }
    return size;
}

// Zero a record of the given kind's size (null-safe).
static inline void CItem_clearRec(void* rec, u32 kind) {
    s32 size = getItemKindSize(kind);
    if (rec != nullptr && size != 0) {
        memset(rec, 0, (u32)size);
    }
}

// Copies as many bytes as a record of the kind has.
CItemData* CItemData::copyRecord(const CItemData* src) {
    u32 w = src->mBits;
    int size = getItemKindSize((u16)((w >> 16) & 0xF));
    memcpy(this, src, size);
    return this;
}

// The same as copyRecord.
CItemData& CItemData::operator=(const CItemData& other) {
    memcpy(this, &other, getItemKindSize(other.mWord.mKind));
    return *this;
}

void CItemData::setRank(u32 rank) {
    getImpl()->setRank(this, rank);
}

// Makes the item block anew, empty.
void CItemBlock::create() {
    if (spItemBlock != nullptr) {
        operator delete(spItemBlock);
        spItemBlock = nullptr;
    }
    u32 size = 0x12120;
    spItemBlock = static_cast<CItemBlock*>(::operator new(size, mtl::MemManager::getHandleMEM2()));
    memset(spItemBlock, 0, size);
}

// name-guess
void CItemBlock::destroy() {
    if (spItemBlock != nullptr) {
        operator delete(spItemBlock);
        spItemBlock = nullptr;
    }
}

// The party's money, at most 999999999.
void CItemBlock::setMoney(u32 value) {
    u32 money = 999999999u;
    if (value <= 999999999u) {
        money = value;
    }
    CItemBlock* blk = spItemBlock;
    blk->mMoney = money;
}

// The sum has 64 bits, so it can not wrap.
void CItemBlock::addMoney(u32 value) {
    unsigned long long sum = (unsigned long long)spItemBlock->mMoney + value;
    if (sum > 999999999ULL)
        sum = 999999999ULL;
    setMoney((u32)sum);
}

u32 CItemBlock::getMoney() { return spItemBlock->mMoney; }

// Characters who bring ten more places for each kind of equipment and the materials when they join.
u16 sPlaceGivingChars[6] = {cf::CHARA_FIORA, cf::CHARA_SHARLA, cf::CHARA_RIKI, cf::CHARA_MELIA, cf::CHARA_FIORA_MECHON, 11};

void CItemBlock::setCharPlaces(u32 charId, u32 set) {
    if (charId < 1) return;
    if (charId > 11) return;
    u32 bit = 1u << charId;
    if (set != 0) {
        for (int i = 0; i < 6; i++) {
            if (charId == sPlaceGivingChars[i]) spItemBlock->mCharPlaceBits |= bit;
        }
    } else {
        spItemBlock->mCharPlaceBits &= ~bit;
    }
}

// Notes whether the item block holds equipment of this kind for the character. Returns 1 when that changed something.
u32 CItemBlock::setHeldFlag(u32 charId, u32 set, u32 kind) {
    u32 result = 0;
    if (1 <= charId && charId <= 11) {
        u32 bit = 1u << charId;
        if (set != 0) {
            if (kind == ITEM_KIND_WEAPON) {
                if ((spItemBlock->mHeldWeapons & bit) == 0) result = 1;
                spItemBlock->mHeldWeapons |= bit;
            } else if (kind == ITEM_KIND_HEAD) {
                if ((spItemBlock->mHeldHeads & bit) == 0) result = 1;
                spItemBlock->mHeldHeads |= bit;
            } else if (kind == ITEM_KIND_BODY) {
                if ((spItemBlock->mHeldBodies & bit) == 0) result = 1;
                spItemBlock->mHeldBodies |= bit;
            } else if (kind == ITEM_KIND_ARM) {
                if ((spItemBlock->mHeldArms & bit) == 0) result = 1;
                spItemBlock->mHeldArms |= bit;
            } else if (kind == ITEM_KIND_WAIST) {
                if ((spItemBlock->mHeldWaists & bit) == 0) result = 1;
                spItemBlock->mHeldWaists |= bit;
            } else if (kind == ITEM_KIND_LEGG) {
                if ((spItemBlock->mHeldLegs & bit) == 0) result = 1;
                spItemBlock->mHeldLegs |= bit;
            }
        } else {
            if (kind == ITEM_KIND_WEAPON) {
                if ((spItemBlock->mHeldWeapons & bit) != 0) result = 1;
                spItemBlock->mHeldWeapons &= ~bit;
            } else if (kind == ITEM_KIND_HEAD) {
                if ((spItemBlock->mHeldHeads & bit) != 0) result = 1;
                spItemBlock->mHeldHeads &= ~bit;
            } else if (kind == ITEM_KIND_BODY) {
                if ((spItemBlock->mHeldBodies & bit) != 0) result = 1;
                spItemBlock->mHeldBodies &= ~bit;
            } else if (kind == ITEM_KIND_ARM) {
                if ((spItemBlock->mHeldArms & bit) != 0) result = 1;
                spItemBlock->mHeldArms &= ~bit;
            } else if (kind == ITEM_KIND_WAIST) {
                if ((spItemBlock->mHeldWaists & bit) != 0) result = 1;
                spItemBlock->mHeldWaists &= ~bit;
            } else if (kind == ITEM_KIND_LEGG) {
                if ((spItemBlock->mHeldLegs & bit) != 0) result = 1;
                spItemBlock->mHeldLegs &= ~bit;
            }
        }
    }
    return result;
}

u32 CItemBlock::testHeldFlag(u32 charId, u32 kind) {
    if (1 <= charId && charId <= 11) {
        u32 bit = 1u << charId;
        if (kind == ITEM_KIND_WEAPON) {
            return (spItemBlock->mHeldWeapons & bit) != 0;
        }
        if (kind == ITEM_KIND_HEAD) {
            return (spItemBlock->mHeldHeads & bit) != 0;
        }
        if (kind == ITEM_KIND_BODY) {
            return (spItemBlock->mHeldBodies & bit) != 0;
        }
        if (kind == ITEM_KIND_ARM) {
            return (spItemBlock->mHeldArms & bit) != 0;
        }
        if (kind == ITEM_KIND_WAIST) {
            return (spItemBlock->mHeldWaists & bit) != 0;
        }
        if (kind == ITEM_KIND_LEGG) {
            return (spItemBlock->mHeldLegs & bit) != 0;
        }
        return 0;
    }
    return 0;
}

// Number of items of this kind that are held for characters who are away.
s32 CItemBlock::countHeld(u32 kind) {
    s32 count = 0;
    for (u32 i = 1; i <= 11; i++) {
        if (kind == ITEM_KIND_GEM) {
            for (int j = 0; j < 8; j++) {
                CItemGemOwner* owner = getGemOwner(i, j);
                if (owner->mSlot > 0) count++;
            }
        } else if (testHeldFlag(i, kind) != 0) {
            count++;
        }
    }
    return count;
}

unsigned short CItemBlock::getSortType(int index) {
    return spItemBlock->mSortTypes[index];
}

void CItemBlock::setSortType(int index, short value) {
    spItemBlock->mSortTypes[index] = value;
}

__declspec(noinline) CItemData* CItemBlock::getHeldItem(s32 kind, u32 charId, u32 gem) {
    if (charId - 1 > 10) return nullptr;
    switch (kind) {
    case ITEM_KIND_WEAPON: return &spItemBlock->mWeapons[charId + 150];
    case ITEM_KIND_HEAD: return &spItemBlock->mHeads[charId + 150];
    case ITEM_KIND_BODY: return &spItemBlock->mBodies[charId + 150];
    case ITEM_KIND_ARM: return &spItemBlock->mArms[charId + 150];
    case ITEM_KIND_WAIST: return &spItemBlock->mWaists[charId + 150];
    case ITEM_KIND_LEGG: return &spItemBlock->mLegs[charId + 150];
    case ITEM_KIND_GEM: return (CItemData*)spItemBlock->mHeldGems[gem + (charId - 1) * 8];
    }
    return nullptr;
}

// Where the held gem number `gem` of a character belongs.
CItemGemOwner* CItemBlock::getGemOwner(u32 charId, u32 gem) {
    return &spItemBlock->mGemOwners[gem + (charId - 1) * 8];
}

// Gives more places for items, 30 at most in all.
void CItemBlock::addItemLimit(u32 num) {
    spItemBlock->mExtraPlaces += num;
    u32 total = spItemBlock->mExtraPlaces;
    spItemBlock->mExtraPlaces = total > 30 ? 30 : total;
}

void CItemBlock::clearItemLimit() {
    spItemBlock->mExtraPlaces = 0;
    spItemBlock->mCharPlaceBits = 0;
}

static inline u32 testCharPlaces(u32 charId) {
    if (charId >= 1 && charId <= 11) {
        return (spItemBlock->mCharPlaceBits & (1 << charId)) != 0;
    }
    return 0;
}

// The records of a kind, their number and their size. Crystals, gems and the kinds that are not equipment or materials
// always have the same number of places.
u8* CItemBlock::getKindList(u32 kind, s32* outCount, s32* outStride) {
    void* result = nullptr;

    getGameFlag(0x80c);

    *outCount = 0;

    // Ten more places for each bit of mCharPlaceBits.
    for (int i = 1; i <= 11; i++) {
        if (testCharPlaces(i)) {
            *outCount += 10;
        }
    }

    u32 cnt = spItemBlock->mExtraPlaces;
    spItemBlock->mExtraPlaces = cnt > 30 ? 30 : cnt;

    CItemBlock* blk = spItemBlock;
    u32 add = blk->mExtraPlaces + 60;

    switch (kind) {
        case ITEM_KIND_WEAPON:
            *outStride = 52;
            result = blk->mWeapons;
            *outCount += add;
            break;
        case ITEM_KIND_HEAD:
            *outStride = 52;
            result = blk->mHeads;
            *outCount += add;
            break;
        case ITEM_KIND_BODY:
            *outStride = 52;
            result = blk->mBodies;
            *outCount += add;
            break;
        case ITEM_KIND_ARM:
            *outStride = 52;
            result = blk->mArms;
            *outCount += add;
            break;
        case ITEM_KIND_WAIST:
            *outStride = 52;
            result = blk->mWaists;
            *outCount += add;
            break;
        case ITEM_KIND_LEGG:
            *outStride = 52;
            result = blk->mLegs;
            *outCount += add;
            break;
        case ITEM_KIND_MATERIAL:
            *outStride = 8;
            result = blk->mMaterials;
            *outCount += add;
            break;
        case ITEM_KIND_CRYSTAL:
            *outStride = 28;
            result = blk->mCrystals;
            *outCount = 300;
            break;
        case ITEM_KIND_GEM:
            *outStride = 16;
            result = blk->mGems;
            *outCount = 300;
            break;
        case ITEM_KIND_COLLECT:
            *outStride = 8;
            result = blk->mCollects;
            *outCount = 300;
            break;
        case ITEM_KIND_VALUABLE:
            *outStride = 8;
            result = blk->mValuables;
            *outCount = 200;
            break;
        case ITEM_KIND_ARTS:
            *outStride = 8;
            result = blk->mArts;
            *outCount = 240;
            break;
        case ITEM_KIND_NONE:
        case ITEM_KIND_NULL:
        default:
            *outStride = 0;
            *outCount = 0;
            break;
    }

    return static_cast<u8*>(result);
}

u32 CItemBlock::countPlaces(u16 kind) {
    s32 count, stride;
    getKindList(kind, &count, &stride);
    return (u32)count;
}

// Item `index` of the list of kind `kind`. Every case is the same, but retail has them all.
CItemData* CItemBlock::getKindItem(u32 kind, s16 index) {
    if (index == -1) return nullptr;
    s32 count;
    s32 stride;
    u8* rec = getKindList(kind, &count, &stride);
    if (rec != nullptr) {
        s32 idx;
        switch (kind) {
        case ITEM_KIND_NONE:
            idx = index;
            break;
        case ITEM_KIND_NULL:
            idx = index;
            break;
        case ITEM_KIND_WEAPON:
            idx = index;
            break;
        case ITEM_KIND_GEM:
            idx = index;
            break;
        case ITEM_KIND_HEAD:
            idx = index;
            break;
        case ITEM_KIND_BODY:
            idx = index;
            break;
        case ITEM_KIND_ARM:
            idx = index;
            break;
        case ITEM_KIND_WAIST:
            idx = index;
            break;
        case ITEM_KIND_LEGG:
            idx = index;
            break;
        case ITEM_KIND_CRYSTAL:
            idx = index;
            break;
        case ITEM_KIND_COLLECT:
            idx = index;
            break;
        case ITEM_KIND_MATERIAL:
            idx = index;
            break;
        case ITEM_KIND_VALUABLE:
            idx = index;
            break;
        case ITEM_KIND_ARTS:
            idx = index;
            break;
        default:
            idx = index;
            break;
        }
        rec += stride * idx;
    }
    return (CItemData*)rec;
}

// Free places for this kind. Of those for equipment and gems some are kept for what is held for the characters who are
// away.
s32 CItemBlock::countEmpty(u32 kind) {
    s32 count, stride;
    s32 result = 0;
    u8* list = getKindList(kind, &count, &stride);
    if (list != nullptr) {
        s32 step = stride; // a copy, the callers differ without it
        for (s32 i = 0; i < count; i++) {
            CItemData* rec = (CItemData*)(list + i * step);
            if (rec->mBits == 0) result++;
        }
        if (kind - ITEM_KIND_WEAPON <= ITEM_KIND_LEGG - ITEM_KIND_WEAPON) {
            result -= countHeld(kind);
            if (result < 0) result = 0;
        }
    }
    return result;
}

// Finds a place for one more item, *pOut is its number. The kinds 10 to 13 go to a record with the same item as long as
// it has less than 99.
CItemData* CItemBlock::findFreeItem(u32 kind, s16* pOut, u32 itemId) {
    *pOut = -1;
    s32 count;
    s32 stride;
    u8* list = getKindList(kind, &count, &stride);
    if (list != nullptr) {
        // The casts to u16 are needed: `arg - 10 <= 3` changes the code.
        u32 isStacked = 0;
        if ((int)(u16)kind >= ITEM_KIND_COLLECT && (int)(u16)kind <= ITEM_KIND_ARTS) {
            isStacked = 1;
        }
        if (isStacked) {
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (itemId == rec->mWord.mId && rec->mNum < 99) {
                    if (rec->mBits == 0) return nullptr;
                    *pOut = (s16)i;
                    return rec;
                }
            }
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (rec->mBits == 0) {
                    *pOut = (s16)i;
                    return rec;
                }
            }
        } else {
            if ((u32)(kind - ITEM_KIND_WEAPON) <= ITEM_KIND_LEGG - ITEM_KIND_WEAPON && countEmpty(kind) == 0) return nullptr;
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (rec->mBits == 0) {
                    *pOut = (s16)i;
                    return rec;
                }
            }
        }
    }
    return nullptr;
}

// Kind and row of an item, and the table that the row belongs to. `itemId` is u32: the callers do not cut it.
BdatHeader* getItemKindBdat(u32 itemId, u16* outKind, u16* outRow) {
    BdatHeader* handle = ::cf::CfBdat::spItmItemListFileData;
    BdatValue kind, row;
    kind = getBdatStringColumnValue(handle, "itemType", itemId);
    *outKind = kind.h;
    row = getBdatStringColumnValue(handle, "itemID", itemId);
    *outRow = row.h;
    BdatHeader* result = nullptr;
    switch (*outKind) {
    case ITEM_KIND_WEAPON: result = ::cf::CfBdat::spItmWpnListFileData; break;
    case ITEM_KIND_HEAD:
    case ITEM_KIND_BODY:
    case ITEM_KIND_ARM:
    case ITEM_KIND_WAIST:
    case ITEM_KIND_LEGG: result = ::cf::CfBdat::spItmEquipListFileData; break;
    case ITEM_KIND_CRYSTAL: result = ::cf::CfBdat::spItmCrystalListFileData; break;
    case ITEM_KIND_GEM: result = ::cf::CfBdat::spBtlSkillListFileData; break;
    case ITEM_KIND_COLLECT: result = ::cf::CfBdat::spItmCollectListFileData; break;
    case ITEM_KIND_MATERIAL: result = ::cf::CfBdat::spItmMaterialListFileData; break;
    case ITEM_KIND_VALUABLE: result = ::cf::CfBdat::spItmValuableListFileData; break;
    case ITEM_KIND_ARTS: result = ::cf::CfBdat::spItmArtsListFileData; break;
    }
    return result;
}

// Kind of an item id.
u16 getItemKind(u16 itemId) {
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", itemId);
    return itemType.h;
}

// Row of an item id in the table of its kind, 0 for none.
u16 getItemRow(u16 itemId) {
    BdatHeader* handle = ::cf::CfBdat::spItmItemListFileData;
    if (itemId != 0) {
        BdatValue row = getBdatStringColumnValue(handle, "itemID", itemId);
        return row.h;
    }
    return 0;
}

// How many of an item the party has.
u32 CItemBlock::countItem(u16 itemId) {
    u32 result = 0;
    if (itemId != 0) {
        s32 count, stride;
        BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", itemId);
        u8* list = getKindList(itemType.h, &count, &stride);
        if (list != nullptr) {
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (itemId == (rec->mBits >> 20)) {
                    result += rec->mNum;
                }
            }
        }
    }
    return result;
}

// Makes this `num` items of an id. Weapons and armour are single and get the part they belong to.
void CItemData::initItem(u32 itemId, u32 num) {
    u16 kind;
    u16 row;
    getItemKindBdat(itemId, &kind, &row);
    u16 age = mAge;
    CItem_clearRec(this, kind);
    SetIdent(itemId, kind, row);
    mAge = age;
    if (kind == ITEM_KIND_NULL) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_WEAPON) {
        mNum = 1;
        getImpl()->setEquipPart(this, 6);
    } else if (kind >= ITEM_KIND_HEAD && kind <= ITEM_KIND_LEGG) {
        mNum = 1;
        u32 part = 0;
        if (kind == ITEM_KIND_HEAD) {
            part = 1;
        } else if (kind == ITEM_KIND_BODY) {
            part = 2;
        } else if (kind == ITEM_KIND_ARM) {
            part = 3;
        } else if (kind == ITEM_KIND_WAIST) {
            part = 4;
        } else if (kind == ITEM_KIND_LEGG) {
            part = 5;
        }
        getImpl()->setEquipPart(this, part);
    } else if (kind == ITEM_KIND_CRYSTAL) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_GEM) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_COLLECT) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_MATERIAL) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_VALUABLE) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_ARTS) {
        mNum = (u8)num;
    }
}

void cf::ItemImpl::setEquipPart(CItemData* item, u32 part) {}

// Makes this a crystal made by the player, with skill `id` and rank 1.
void CItemData::initMadeCrystal(u16 id) {
    CItem_clearRec(this, ITEM_KIND_CRYSTAL);
    mAttr.mState = ITEM_STATE_MADE;
    SetIdent(0x610, ITEM_KIND_CRYSTAL, id);
    mNum = 1;
    getImpl()->setSkillId(this, id);
    getImpl()->setRank(this, 1);
    mAttr.mAtr = cf::ELEMENT_FIRE;
}

void cf::ItemImpl::setSkillId(CItemData* item, u16 id) {}

// Makes this a crystal of the item list.
void CItemData::initListCrystal(u32 itemId) {
    initItem(itemId, 1);
    mAttr.mState = ITEM_STATE_LIST;
}

// Whether one record holds a number of the items (CItemData::mNum): kinds 10-13.
static inline bool isStackedKind(u32 kind) {
    bool isStacked = false;
    if (kind - 10 <= 3) isStacked = true;
    return isStacked;
}

// Raises the age of every item of the kinds 2 to 13.
static inline void CItem_raiseAges() {
    s32 i;
    s32 kind;
    s32 n;
    for (kind = ITEM_KIND_WEAPON; kind < ITEM_KIND_ARTS + 1; kind++) {
        s32 stride, count;
        CItemBlock::getKindList(kind, &count, &stride);
        n = count;
        for (i = 0; i < n; i++) {
            CItemData* rec = CItemBlock::getKindItem(kind, (s16)i);
            if (rec != nullptr && rec->mBits != 0 && rec->mAge < 0xffffu) {
                rec->mAge++;
            }
        }
    }
}

// Adds `num` of an item. The kinds 10 to 13 are counted up on the item that is there already, to 99 at most;
// the others, and the first of these, take a free place and *pOutIndex is its number. *pOutAdded is how many were
// added. nullptr when there is no room.
CItemData* CItemBlock::findOrCreateItem(u16 itemId, s16* pOutIndex, u32 num, u32* pOutAdded) {
    *pOutIndex = -1;
    *pOutAdded = 0;
    if (itemId == 0) return nullptr;
    BdatValue percent;
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", itemId);
    u32 isStacked = 0;
    if ((u32)(itemType.h - ITEM_KIND_COLLECT) <= ITEM_KIND_ARTS - ITEM_KIND_COLLECT) isStacked = 1;
    CItemData* result;
    if (isStacked) {
        result = findItem(itemId);
        if (result == nullptr) {
            result = findFreeItem(itemType.h, pOutIndex, itemId);
        }
    } else {
        result = findFreeItem(itemType.h, pOutIndex, itemId);
    }
    if (result != nullptr) {
        u32 count;
        if (isStacked) {
            s32 rem = 99 - result->mNum;
            if (rem == 0) return nullptr;
            if ((s32)num > rem) {
                count = 99;
                *pOutAdded += (u32)rem;
            } else {
                // *pOutAdded comes first: the other order changes the code.
                *pOutAdded += num;
                count = num + result->mNum;
            }
        } else {
            count = 1;
            *pOutAdded = 1;
        }
        CItem_raiseAges();
        (result)->initItem(itemId, count);
        result->mAge = 0;
    }
    if (result != nullptr) {
        result->getImpl()->setup(result);
        if (((result->mBits >> 16) & 0xF) == ITEM_KIND_GEM) {
            percent = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "percent", itemId);
            u32 pct = percent.b;
            if (pct != 0) {
                result->getImpl()->setSkillValue(result, pct);
            }
        }
    }
    return result;
}

void cf::ItemImpl::setup(CItemData* item) {}

void cf::ItemImpl::setSkillValue(CItemData* item, u32 value) {}

// As CItemBlock::findOrCreateItem, without the two results.
CItemData* CItemBlock::addItem(u16 itemId, u32 num) {
    s16 index;
    u32 added;
    return findOrCreateItem(itemId, &index, num, &added);
}

// Finds a free place for this item; *pStride is the size of the record there and *pOut its number.
CItemData* CItemData::findFreeRec(s32* pStride, s16* pOut) {
    CItemData* item = this;
    *pOut = -1;
    if (item == nullptr) return nullptr;
    s32 count;
    u8* list = CItemBlock::getKindList((item->mBits >> 16) & 0xF, &count, pStride);
    if (list != nullptr) {
        u32 kind = (item->mBits >> 16) & 0xF;
        if ((kind - ITEM_KIND_WEAPON) <= ITEM_KIND_LEGG - ITEM_KIND_WEAPON && CItemBlock::countEmpty(kind) == 0) return nullptr;
        for (s32 i = 0; i < count; i++) {
            CItemData* rec = (CItemData*)(list + (*pStride) * i);
            if (rec->mBits == 0) {
                *pOut = (s16)i;
                return rec;
            }
        }
    }
    return nullptr;
}

// The first record with this item, nullptr when the party has none.
CItemData* CItemBlock::findItem(u32 itemId) {
    s32 count, stride;
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", itemId);
    if (itemType.h == 0) return nullptr;
    u8* list = getKindList(itemType.h, &count, &stride);
    if (list != nullptr) {
        for (s32 i = 0; i < count; i++) {
            CItemData* rec = (CItemData*)(list + i * stride);
            if (itemId == (rec->mBits >> 20)) return rec;
        }
    }
    return nullptr;
}

// Moves the items of a kind together. out[i] is the new place of the item that was at i, -1 when there was none.
// `capacity`, the size of `out`, is not looked at.
int CItemBlock::compactKindList(u32 kind, s16* out, s32 capacity) {
    s32 count;
    s32 stride;
    u8* list = getKindList(kind, &count, &stride);
    if (list == nullptr) return 0;
    u32 total = stride * count;
    u8* buf = (u8*)mtl::MemManager::allocate_head(mtl::MemManager::getHandleMEM2(), total, 4);
    memset(buf, 0, total);
    for (s32 i = 0; i < count; i++) out[i] = -1;
    s32 dst = 0;
    for (s32 src = 0; src < count; src++) {
        const u8* srcPtr = list + stride * src;
        u8* dstPtr = buf + stride * dst;
        if (*(u32*)srcPtr != 0) {
            memcpy(dstPtr, srcPtr, stride);
            out[src] = dst;
            dst++;
        }
    }
    memcpy(list, buf, total);
    if (buf != nullptr) mtl::MemManager::deallocate(buf);
    return 1;
}

// The younger item, the one with the lower number, comes first.
int compareItemAge(CItemData* const& a, CItemData* const& b) {
    return a->mAge < b->mAge;
}

// Gives the items of a kind the ages 1, 2 and so on, in the order they have. Returns the first number that is not used.
s32 CItemBlock::renumberAges(u32 kind) {
    s32 result = 1;
    s32 count, stride;
    u8* list = getKindList(kind, &count, &stride);
    if (list == nullptr) return 1;
    CItemAgeSortBuf* buf = static_cast<CItemAgeSortBuf*>(::operator new(0x644, mtl::MemManager::getHandleMEM2()));
    buf->mCount = 0;
    for (s32 i = 0; i < count; i++) {
        CItemData* rec = (CItemData*)(list + stride * i);
        if (rec->mBits != 0) {
            buf->mRecs[buf->mCount++] = rec;
        }
    }
    s32 n = buf->mCount;
    if (n == 1) {
        buf->mRecs[0]->mAge = 1;
        result = 2;
    } else if (n >= 2) {
        CItemData** pBase = buf->mRecs;
        CItemData** pEnd = pBase + n;
        std::sort(pBase, pEnd, compareItemAge);
        CItemData** p = buf->mRecs;
        s32 i = 0;
        while (i < buf->mCount) {
            (*p)->mAge = (u16)result;
            p++;
            result++;
            i++;
        }
    }
    if (buf != nullptr) operator delete(buf);
    return result;
}


// Renumbers the ages of every kind. The highest one is worked out but not used.
void CItemBlock::renumberAllAges() {
    s32 best = 1;
    for (s32 i = ITEM_KIND_WEAPON; i < ITEM_KIND_ARTS + 1; i++) {
        s32 r = renumberAges(i);
        u16 bb = (u16)best;
        if (bb < (u16)r)
            best = r;
    }
}

// Notes what the characters wear and takes it off, the gems too, so that the items can move.
void CItemPartySlots::takeEquipmentOff() {
    CItemData* rec;
    u16 t;
    // Rows 1 to 13, so row 13 of each table lies behind its end, as in retail.
    for (s32 id = 1; id <= 13; id++) {
        cf::CtrlObjectParamEntry* cd = cf::CtrlObjectParamWork::getCharEntry((u16)id);
        for (s32 k = 0; k <= 7; k++) {
            mGemIds[id][k] = -1;
            mGemParts[id][k] = -1;
            mGemSlots[id][k] = -1;
        }
        s32 n = 0;
        for (s32 s = 0; s <= cf::CtrlObjectParamEquipStats::SLOT_WEAPON; s++) {
            mSlots[id][s] = -1;
            if (cd->equip.hasItem(s)) {
                rec = cd->getEquipItem(s);
                if (rec->mBits == 0) {
                    cd->writeEquipSlot(s, -1);
                } else {
                    u16 count = (u16)rec->getImpl()->getSlotNum(rec);
                    for (s32 k = 0; k < count; k++) {
                        u32 v = rec->getImpl()->getSlotGemId(rec, (u32)k);
                        if ((s16)v != -1) {
                            mGemIds[id][n] = (s16)v;
                            mGemParts[id][n] = (s16)s;
                            mGemSlots[id][n] = (s16)k;
                            n++;
                        }
                    }
                }
                rec->getImpl()->clearSlotGems(rec);
            }
            t = cd->mItemIds[(u16)s];
            mSlots[id][s] = (s16)cd->getEquipSlot((u32)s);
            cd->writeEquipSlot(s, -1);
            cd->setSlotRowId((u16)s, t);
        }
    }
}

// Takes the gems out of all items of a kind.
static inline void CItem_clearKindSlotGems(u32 kind) {
    s32 count;
    s32 stride;
    u8* list = CItemBlock::getKindList(kind, &count, &stride);
    if (list != nullptr) {
        for (s32 i = 0; i < count; i++) {
            CItemData* rec = (CItemData*)(list + stride * i);
            if (rec->mBits != 0) {
                rec->getImpl()->clearSlotGems(rec);
            }
        }
    }
}

// Closes the gaps in the lists of all kinds, and gives the characters their equipment and gems back from the new places.
s32 CItemBlock::compactAllKinds() {
    cf::CfGameManager::checkAllItems();
    s16* buf = (s16*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM2(), 1200 * sizeof(s16), 4);
    CItemPartySlots slots;
    s16 unusedPlaces[300];
    slots.takeEquipmentOff();
    CItem_clearKindSlotGems(ITEM_KIND_WEAPON);
    CItem_clearKindSlotGems(ITEM_KIND_HEAD);
    CItem_clearKindSlotGems(ITEM_KIND_BODY);
    CItem_clearKindSlotGems(ITEM_KIND_ARM);
    CItem_clearKindSlotGems(ITEM_KIND_WAIST);
    CItem_clearKindSlotGems(ITEM_KIND_LEGG);
    // The new places: 300 of the gems, then 150 of each kind of equipment.
    compactKindList(ITEM_KIND_GEM, buf, 300);
    compactKindList(ITEM_KIND_WEAPON, &buf[300], 150);
    compactKindList(ITEM_KIND_HEAD, &buf[450], 150);
    compactKindList(ITEM_KIND_BODY, &buf[600], 150);
    compactKindList(ITEM_KIND_ARM, &buf[750], 150);
    compactKindList(ITEM_KIND_WAIST, &buf[900], 150);
    compactKindList(ITEM_KIND_LEGG, &buf[1050], 150);
    for (s32 k = ITEM_KIND_CRYSTAL; k < ITEM_KIND_ARTS + 1; k++) {
        compactKindList(k, unusedPlaces, 300);
    }
    for (s32 id = 1; id <= 13; id++) {
        cf::CtrlObjectParamEntry* cd = cf::CtrlObjectParamWork::getCharEntry((u16)id);
        for (s32 i = 0; i <= cf::CtrlObjectParamEquipStats::SLOT_WEAPON; i++) {
            s16 slotItem = slots.mSlots[id][i];
            if (slotItem == -1) continue;
            s16 slotVal = -1;
            // A switch changes the code.
            if (i == cf::CtrlObjectParamEquipStats::SLOT_HEAD) {
                slotVal = buf[450 + slotItem];
            } else if (i == cf::CtrlObjectParamEquipStats::SLOT_BODY) {
                slotVal = buf[600 + slotItem];
            } else if (i == cf::CtrlObjectParamEquipStats::SLOT_ARM) {
                slotVal = buf[750 + slotItem];
            } else if (i == cf::CtrlObjectParamEquipStats::SLOT_WAIST) {
                slotVal = buf[900 + slotItem];
            } else if (i == cf::CtrlObjectParamEquipStats::SLOT_LEGG) {
                slotVal = buf[1050 + slotItem];
            } else if (i == cf::CtrlObjectParamEquipStats::SLOT_WEAPON) {
                slotVal = buf[300 + slotItem];
            }
            cd->writeEquipSlot(i, slotVal);
            CItemData* rec = cd->getEquipItem(i);
            for (s32 j = 0; j < 8; j++) {
                if (slots.mGemParts[id][j] == i) {
                    s16 slot2 = slots.mGemIds[id][j];
                    if (slot2 != -1) {
                        rec->getImpl()->setSlotGemId(
                            rec, slots.mGemSlots[id][j], buf[slot2]);
                    }
                }
            }
        }
    }
    if (buf != nullptr) mtl::MemManager::deallocate(buf);
    cf::CfGameManager::checkAllItems();
    return 1;
}

// Puts a copy of the item into the item block. *pOut is its number there, -1 when there is no room. name-guess
CItemData* CItemData::addToItemBlock(s16* pOut) {
    if (pOut != nullptr) {
        *pOut = -1;
    }
    if (this == nullptr || (mBits >> 20) == 0) {
        return nullptr;
    }
    u32 added;
    s32 stride;
    BdatValue itemType;
    s32 count;
    s32 stride2;
    s16 index;
    itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", mBits >> 20);
    bool isStacked = isStackedKind(itemType.h);
    // Declaring any of these at its first use changes the code.
    s32 i;
    s32 n;
    s32 kind;
    CItemData* r;
    if (isStacked) {
        r = CItemBlock::findOrCreateItem(mBits >> 20, &index, mNum, &added);
        if (pOut != nullptr) *pOut = index;
    } else {
        r = findFreeRec(&stride, &index);
        if (r != nullptr) {
            // Every other item gets one older.
            for (kind = ITEM_KIND_WEAPON; kind < ITEM_KIND_ARTS + 1; kind++) {
                CItemBlock::getKindList(kind, &count, &stride2);
                n = count;
                for (i = 0; i < n; i++) {
                    CItemData* rec = CItemBlock::getKindItem(kind, (s16)i);
                    if (rec != nullptr && rec->mBits != 0 && rec->mAge < 0xffffu) {
                        rec->mAge++;
                    }
                }
            }
            memcpy(r, this, (u32)stride);
            if (pOut != nullptr) *pOut = index;
        }
    }
    return r;
}

// Puts a gem that is held for a character back among the gems of the party. *pOut is always -1.
s32 CItemBlock::returnHeldGem(u32 charId, u32 gem, s16* pOut) {
    *pOut = -1;
    if (charId > 11) return 0;
    CItemGemOwner* owner = &spItemBlock->mGemOwners[gem + (charId - 1) * 8];
    CItemData* rec = getHeldItem(ITEM_KIND_GEM, charId, gem);
    s32 added = 0;
    if (rec->mBits != 0) {
        owner->mSlot = 0;
        owner->mGem = 0;
        added = (s32)rec->addToItemBlock(nullptr);
    }
    rec->getImpl()->clear(rec);
    return added;
}

// Takes `count` items of an id away. Returns how many were missing.
s32 CItemBlock::removeItem(u32 itemId, s32 count) {
    if (itemId == 0) {
        return count;
    }
    BdatValue itemType;
    itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", itemId);
    bool isStacked = isStackedKind(itemType.h);
    while (count > 0) {
        CItemData* rec = findItem(itemId);
        if (rec == nullptr) break;
        if (isStacked) {
            u8 held = rec->mNum;
            if (count >= held) {
                count -= held;
                rec->getImpl()->clear(rec);
            } else {
                rec->mNum = (u8)(held - count);
                count = 0;
            }
        } else {
            rec->getImpl()->clear(rec);
            count--;
        }
    }
    return count;
}

// Stands for a space between the parts of a crystal name: a pilcrow in UTF-8. name-guess
char sCrystalNameSpace[3] = "\xC2\xB6";

// name-guess, stripped. Evidence: its three texts stand in the string pool between "itemType" and "cylinder_name".
void CItem_lookupNameColumns(BdatHeader* h, u32 row) {
    getBdatStringColumnValue(h, "エーテル鉱石", row);
    getBdatStringColumnValue(h, "name", row);
    getBdatStringColumnValue(h, "qst_name", row);
}

// A name has three parts, in the order of the language: the rank, the enemy or the skill or the element it comes from,
// and the word for crystal or cylinder.
void buildCrystalName(ml::FixStr<64>& out, u32 state, u32 rank, u32 enemyId, u32 element, u32 cylinder, u32 skillId) {
    out.clear();
    ml::FixStr<64> rankName;
    ml::FixStr<64> baseName;
    ml::FixStr<64> typeName;
    ml::FixStr<64> sep = sCrystalNameSpace;
    if (rank - 1 > 5) rank = 1;
    if (element < cf::ELEMENT_FIRE || rank >= 11) element = cf::ELEMENT_FIRE;
    BdatHeader* names = ::cf::CfBdat::spMnuItemFileData;
    rankName = getBdatStringColumnValue(names, "name", rank + 0x94).asStr();
    BdatHeader* enemies = ::cf::CfBdat::spBtlEneListFileData;
    BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
    BdatHeader* crystals = ::cf::CfBdat::spBtlCrystalNameListFileData;
    if (state == ITEM_STATE_DROP) {
        if (cylinder != 0) {
            baseName = getBdatStringColumnValue(skills, "cylinder_name", skillId).asStr();
        } else {
            BdatValue nameId = getBdatStringColumnValue(enemies, "c_name_id", enemyId);
            baseName = getBdatStringColumnValue(crystals, "name", nameId.b).asStr();
        }
    } else if (state == ITEM_STATE_MADE) {
        baseName = getBdatStringColumnValue(names, "name", element + 0x8b).asStr();
    } else {
        baseName = getBdatStringColumnValue(names, "name", element + 0x8b).asStr();
    }
    typeName = getBdatStringColumnValue(names, "name", cylinder + 0x9a).asStr();
    switch ((u8)CDeviceSC::getLanguage()) {
    default:
        out = rankName + baseName + typeName;
        break;
    case SC_LANG_DE:
        out = rankName + sep + baseName + typeName;
        break;
    case SC_LANG_EN:
    case SC_LANG_NL:
        out = rankName + sep + baseName + sep + typeName;
        break;
    case SC_LANG_FR:
        out = typeName + sep + baseName + sep + rankName;
        break;
    case SC_LANG_IT:
        out = rankName + typeName + sep + baseName;
        break;
    case SC_LANG_SP:
        out = typeName + sep + baseName + sep + rankName;
        break;
    }
}

// Makes this a gem with the given skill, of rank 1 to 6.
void CItemData::initGem(u32 itemId, u32 skillId, u16 rank) {
    rank = rank < 1 ? 1 : (rank > 6 ? 6 : rank);
    CItem_clearRec(this, ITEM_KIND_GEM);
    mAttr.mState = ITEM_STATE_MADE;
    SetIdent(itemId, ITEM_KIND_GEM, itemId);
    mWord.mRank = rank;
    mWord.mRow = skillId;
    mNum = 1;
    getImpl()->setup(this);
}

// These functions each go through the numbered columns of one kind of item in a drop list, and add the first one whose
// percentage is drawn. They return the number of items added, 1 or 0.
s32 CItemFour::rollCrystal(u32 row, u32 unused, BdatHeader* bdat, u32 rarity, u32 enemyId) {
    CItemFour* block = this;
    static char* sIdCol = "crystal1";
    static char* sRateCol = "crystal1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    s32 idx = sLen;
    for (s32 i = 0; i < 2; i++) {
        int ch = '1' + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        int pct = getBdatStringColumnValue(bdat, sRateCol, row).b;
        int rnd = ml::math::mtRand(100);
        if (id.h != 0 && rnd < pct) {
            s32 size = getItemKindSize(ITEM_KIND_CRYSTAL);
            if (size != 0) {
                memset(&local, 0, (u32)size);
            }
            local.mAttr.mState = ITEM_STATE_DROP;
            local.SetIdent(id.h, ITEM_KIND_CRYSTAL, id.h);
            local.mNum = 1;
            local.getImpl()->setEnemyId(&local, (u16)enemyId);
            local.getImpl()->setup(&local);
            local.getImpl()->setDropRow(&local, row);
            local.mWord.mRarity = rarity;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

void cf::ItemImpl::setEnemyId(CItemData* item, u16 id) {}

void cf::ItemImpl::setDropRow(CItemData* item, u32 row) {}

s32 CItemFour::rollWeapon(u32 row, u32 unused, BdatHeader* bdat, u32 rarity) {
    CItemFour* block = this;
    static char* sIdCol = "wpn1";
    static char* sRateCol = "wpn1Per";
    static char* sSlotCol = "wpn1_slot";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    s32 idx = sLen;
    for (s32 i = 0; i < 4; i++) {
        int ch = '1' + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        sSlotCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b * 100;
        int slotNum = getBdatStringColumnValue(bdat, sSlotCol, row).b;
        int r = ml::math::mtRand(10000);
        if (id.h != 0 && (u32)r < (u32)chance) {
            (&local)->initItem(id.h, 1);
            local.getImpl()->setup(&local);
            local.getImpl()->setSlotNum(&local, (u32)slotNum);
            local.mWord.mRarity = rarity;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

s32 CItemFour::rollUniqueWeapon(u32 row, u32 unused, BdatHeader* bdat, u32 rarity) {
    CItemFour* block = this;
    static char* sIdCol = "uni_wpn1";
    static char* sRateCol = "uni_wpn1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    s32 idx = sLen;
    for (s32 i = 0; i < 8; i++) {
        int ch = '1' + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initItem(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mRarity = rarity;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

s32 CItemFour::rollEquip(u32 row, u32 unused, BdatHeader* bdat, u32 rarity) {
    CItemFour* block = this;
    static char* sIdCol = "equip1";
    static char* sRateCol = "equip1Per";
    static char* sSlotCol = "equip1_slot";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    s32 idx = sLen;
    for (s32 i = 0; i < 4; i++) {
        int ch = '1' + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        sSlotCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int slotNum = getBdatStringColumnValue(bdat, sSlotCol, row).b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initItem(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mRarity = rarity;
            local.getImpl()->setSlotNum(&local, (u32)slotNum);
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

s32 CItemFour::rollUniqueEquip(u32 row, u32 unused, BdatHeader* bdat, u32 rarity) {
    CItemFour* block = this;
    static char* sIdCol = "uni_equip1";
    static char* sRateCol = "uni_equip1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    s32 idx = sLen;
    for (s32 i = 0; i < 8; i++) {
        int ch = '1' + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initItem(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mRarity = rarity;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

s32 CItemFour::rollArts(u32 row, u32 unused, BdatHeader* bdat, u32 rarity) {
    CItemFour* block = this;
    static char* sIdCol = "arts1";
    static char* sRateCol = "arts1Per";
    CItemData local;
    s32 len = strlen(sIdCol) - 1;
    memset(&local, 0, sizeof(local));
    for (s32 i = 0; i < 8; i++) {
        int ch = '1' + i;
        sIdCol[len] = ch;
        sRateCol[len] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        int pct = getBdatStringColumnValue(bdat, sRateCol, row).b;
        int rnd = ml::math::mtRand(100);
        if (id.h != 0 && rnd < pct) {
            (&local)->initItem(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mRarity = rarity;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Adds the materials of the normal drop list: "materia1" and "materia2", or with `isSteal` once in four times the two
// after them. The first is certain with `isCertain`, unless `isNamed`; the second is when the first was not drawn.
void CItemFour::rollNormalList(u32 row, s32 maxCount, u32 isCertain, u32 isSteal, u32 isNamed) {
    CItemFour* block = this;
    static char* sIdCol = "materia1";
    static char* sRateCol = "materia1Per";
    BdatHeader* handle = ::cf::CfBdat::spCurDropNmlListFileData;
    s32 len = strlen(sIdCol) - 1;
    CItemData local;
    BdatValue id;
    BdatValue rate;
    s32 added = 0;
    s32 start = 0;
    if (isSteal != 0) {
        if (ml::math::mtRand(100) < 25) start = 2;
    }
    for (s32 i = 0; i < 2; i++) {
        int ch = start + (i & 1) + '1';
        sIdCol[len] = ch;
        sRateCol[len] = ch;
        id = getBdatStringColumnValue(handle, sIdCol, row);
        rate = getBdatStringColumnValue(handle, sRateCol, row);
        u8 pct = rate.b;
        int rnd = ml::math::mtRand(100);
        if (isCertain != 0 && isNamed == 0) pct = 100;
        if (i == 1 && added == 0) pct = 100;
        if (id.h != 0 && rnd < pct) {
            (&local)->initItem((u16)id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mRarity = 0;
            block->Append(&local);
            added++;
        }
        if (added >= maxCount) break;
    }
}

// Draws one of the four kinds of a list: each has its percentage, they are tried in turn up to 100 times. The first when
// none is drawn.
static inline s32 CItemFour_pickWeighted(const u16* probs) {
    for (s32 tries = 0; tries < 100; tries++) {
        for (s32 pick = 0; pick < 4; pick++) {
            if (ml::math::mtRand(100) < probs[pick]) return pick;
        }
    }
    return 0;
}

// Adds `count` items of the rare drop list. It goes on until it has them, but not the same one twice in a row.
void CItemFour::rollRareList(u32 row, u32 count, u32 enemyId) {
    BdatHeader* handle = ::cf::CfBdat::spCurDropRarListFileData;
    BdatValue equipRate;
    BdatValue weaponRate;
    BdatValue crystalRate;
    BdatValue artsRate;
    u16 probs[4];
    equipRate = getBdatStringColumnValue(handle, "equip_per", row);
    probs[0] = (u16)equipRate.b;
    weaponRate = getBdatStringColumnValue(handle, "wpn_per", row);
    probs[1] = (u16)weaponRate.b;
    crystalRate = getBdatStringColumnValue(handle, "crystal_per", row);
    probs[2] = (u16)crystalRate.b;
    artsRate = getBdatStringColumnValue(handle, "arts_per", row);
    probs[3] = (u16)artsRate.b;
    s32 added = 0;
    while (added < (s32)count) {
        s32 pick = CItemFour_pickWeighted(probs);
        if (pick == 0) {
            added += rollEquip(row, count, handle, 1);
        } else if (pick == 1) {
            added += rollWeapon(row, count, handle, 1);
        } else if (pick == 2) {
            added += rollCrystal(row, count, handle, 1, enemyId);
        } else if (pick == 3) {
            added += rollArts(row, count, handle, 1);
        }
        if ((s32)count > 1 && added > 1) {
            s32 last = getCount() - 1;
            if (last >= 1 && mItems[last].mWord.mId == mItems[last - 1].mWord.mId) {
                added--;
                mCount--;
            }
        }
    }
}

// As rollRareList, for the super rare drop list.
void CItemFour::rollSuperRareList(u32 row, u32 count) {
    BdatHeader* handle = ::cf::CfBdat::spCurDropSprListFileData;
    u16 probs[4];
    BdatValue artsRate;
    BdatValue weaponRate;
    BdatValue uniqueWeaponRate;
    BdatValue uniqueEquipRate;
    artsRate = getBdatStringColumnValue(handle, "arts_per", row);
    probs[0] = (u16)artsRate.b;
    weaponRate = getBdatStringColumnValue(handle, "wpn_per", row);
    probs[1] = (u16)weaponRate.b;
    uniqueWeaponRate = getBdatStringColumnValue(handle, "uni_wpn_per", row);
    probs[2] = (u16)uniqueWeaponRate.b;
    uniqueEquipRate = getBdatStringColumnValue(handle, "uni_equip_per", row);
    probs[3] = (u16)uniqueEquipRate.b;
    s32 added = 0;
    while (added < (s32)count) {
        s32 pick = CItemFour_pickWeighted(probs);
        if (pick == 0) {
            added += rollArts(row, count, handle, 2);
        } else if (pick == 1) {
            added += rollWeapon(row, count, handle, 2);
        } else if (pick == 2) {
            added += rollUniqueWeapon(row, count, handle, 2);
        } else if (pick == 3) {
            added += rollUniqueEquip(row, count, handle, 2);
        }
        if ((s32)count > 1 && added > 1) {
            s32 last = getCount() - 1;
            if (last >= 1 && mItems[last].mWord.mId == mItems[last - 1].mWord.mId) {
                added--;
                mCount--;
            }
        }
    }
}

// Reads the skills of the crystals and the gems of the other items. Nothing comes of it; perhaps the rest of a check.
void CItemFour::readSlots() {
    CItemFour* block = this;
    for (u32 i = 0; i < block->mCount; i++) {
        CItemData* item = &getItem(i);
        if (getItem(i).mWord.mKind == ITEM_KIND_CRYSTAL || CItem_isKindState(getItem(i).mWord.mKind, item, ITEM_KIND_CRYSTAL, ITEM_STATE_DROP)) {
            for (int j = 0; j < 4; j++) {
                item->getImpl()->getSlotSkillId(item, j);
            }
        } else {
            for (int j = 0; j < (u16)item->getImpl()->getSlotNum(item); j++) {
                item->getImpl()->getSlotGem(item, j);
            }
        }
    }
}

// A u8 column.
static u32 ItemColByte(BdatHeader* handle, const char* col, u32 row) {
    BdatValue t = getBdatStringColumnValue(handle, col, row);
    return t.b;
}

// Fills sBoxItems with what is in the treasure box of a beaten enemy. A better box also has something from the lists below
// it.
void CItemFour::rollEnemyBox(s32 drop, u32 enemyRow) {
    BdatHeader* handle = ::cf::CfBdat::spCurBtlEneListFileData;
    u32 normalRow = ItemColByte(handle, "drop_nml", enemyRow);
    u32 rareRow = ItemColByte(handle, "drop_rar", enemyRow);
    u32 superRareRow = ItemColByte(handle, "drop_spr", enemyRow);
    u32 named = ItemColByte(handle, "named", enemyRow);
    CItemFour* block = &sBoxItems;
    block->mCount = 0;
    u32 isNamed = (named == 2);
    if (drop == ITEM_DROP_NORMAL) {
        block->rollNormalList(normalRow, 2, 0, 0, 0);
    } else if (drop == ITEM_DROP_RARE) {
        block->rollNormalList(normalRow, 1, 1, 0, (u16)isNamed != 0);
        block->rollRareList(rareRow, 2, enemyRow);
    } else if (drop == ITEM_DROP_SUPER_RARE) {
        block->rollNormalList(normalRow, 1, 1, 0, (u16)isNamed != 0);
        block->rollRareList(rareRow, 1, enemyRow);
        block->rollSuperRareList(superRareRow, 2);
    }
}

void CItemFour::clearStolenItems() {
    sStolenItems.mCount = 0;
}

// Adds an item of the enemy's drop list `drop` (ItemDrop) to sStolenItems. Returns whether it got one: there is room for
// four, and only enemies with all three lists have something to steal.
s32 CItemFour::stealItem(s32 drop, u32 enemyRow) {
    CItemFour* blk = &sStolenItems;
    u32 oldCount = blk->getCount();
    if (oldCount >= 4) return 0;
    BdatHeader* handle = ::cf::CfBdat::spCurBtlEneListFileData;
    u32 normalRow = ItemColByte(handle, "drop_nml", enemyRow);
    u32 rareRow = ItemColByte(handle, "drop_rar", enemyRow);
    u32 superRareRow = ItemColByte(handle, "drop_spr", enemyRow);
    if (normalRow == 0 || rareRow == 0 || superRareRow == 0) return 0;
    if (drop == ITEM_DROP_NORMAL) {
        blk->rollNormalList(normalRow, 1, 0, 1, 0);
    } else if (drop == ITEM_DROP_RARE) {
        blk->rollRareList(rareRow, 1, enemyRow);
    } else if (drop == ITEM_DROP_SUPER_RARE) {
        blk->rollSuperRareList(superRareRow, 1);
    }
    return blk->mCount > oldCount;
}

// Opens the window with the up to four items that a gimmick gives (FLD_tboxlist). Returns whether it gives any.
s32 CItemFour::openGimmickBox(u32 id) {
    char buf[16];
    BdatValue gimmickId;
    BdatValue itemId;
    CItemFour* block = &sBoxItems;
    block->mCount = 0;
    CItemData item;
    memset(&item, 0, sizeof(item));
    BdatHeader* handle = ::cf::CfBdat::spFldTboxListFileData;
    s32 base = (s32)CBdat::getRowBase(handle);
    s32 total = (s32)CBdat::getMaxRow(handle);
    for (s32 i = 0; i < total; i++) {
        s32 row = i + base;
        gimmickId = getBdatStringColumnValue(handle, "gimID", row);
        if (id == gimmickId.h) {
            for (s32 j = 1; j <= 4; j++) {
                sprintf(buf, "itm%dID", j);
                itemId = getBdatStringColumnValue(handle, buf, row);
                if (itemId.h != 0) {
                    (&item)->initItem((u16)itemId.h, 1);
                    item.getImpl()->setup(&item);
                    block->Append(&item);
                }
            }
            // Using `block` here changes the code.
            CItemFour* box = &sBoxItems;
            box->readSlots();
            CUIWindowManager::createGetItemMulti(box, 0);
            return block->mCount != 0;
        }
    }
    return 0;
}

u32 cf::ItemImpl::getDropRow(CItemData* item) { return 0; }

u8 cf::ItemImpl::getCrystalType(CItemData* item) { return 1; }

u32 cf::ItemImpl::getSlotSkillValue(CItemData* item, u32 idx) { return 0; }

u32 cf::ItemImpl::getSlotSkillGroup(CItemData* item, u32 idx) { return 0; }

u8 cf::ItemImpl::getEquipPart(CItemData* item) { return 0; }

void cf::ItemKessyouImpl::setSkillRate(CItemData* item, u32 rate) { item->mGem.mWord.mRate = rate; }

u32 cf::ItemKessyouImpl::getSkillRate(CItemData* item) { return item->mGem.mWord.mRate; }

void cf::ItemKessyouImpl::setSkillValue(CItemData* item, u32 value) { item->mGem.mWord.mValue = value; }

int cf::ItemKessyouImpl::getSkillValue(CItemData* item) {
    return (s16)item->mGem.mWord.mValue;
}

u32 cf::ItemKessyouImpl::getSkillGroup(CItemData* item) { return item->mGem.mSlot.mGroup; }

u16 cf::ItemKessyouImpl::getSkillId(CItemData* item) { return item->mGem.mSlot.mId; }

CItemRec* cf::ItemKessyouImpl::getSlotGem(CItemData* item, u32 idx) { return &item->mGem; }

u32 cf::ItemKessyouImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

void cf::ItemKessyouImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemKessyouImpl::getSize() { return 16; }

u32 cf::ItemKessyouImpl::getRank(CItemData* item) { return item->mGem.mWord.mRank; }

void cf::ItemPurifyKessyouImpl::setState(CItemData* item, u32 state) { item->mAttr.mState = state; }

u32 cf::ItemPurifyKessyouImpl::getState(CItemData* item) { return item->mAttr.mState; }

void cf::ItemImpl::setState(CItemData* item, u32 state) {}

u32 cf::ItemImpl::getState(CItemData* item) { return 0; }

void cf::ItemKessyouImpl::setSkillId(CItemData* item, u16 id) {
    item->mGem.mSlot.mId = id;
    item->mGem.mSlot.mGroup = getSkillIdGroup(id);
}

void cf::ItemImpl::setSkillRate(CItemData* item, u32 rate) {}

u32 cf::ItemImpl::getSkillRate(CItemData* item) { return 0; }

int cf::ItemImpl::getSkillValue(CItemData* item) { return 0; }

u32 cf::ItemImpl::getSkillGroup(CItemData* item) { return 0; }

u16 cf::ItemImpl::getSkillId(CItemData* item) { return 0; }

void cf::ItemCrystalImpl::setDropRow(CItemData* item, u32 row) { item->mCrystal.mDropRow = row; }

u32 cf::ItemCrystalImpl::getDropRow(CItemData* item) { return item->mCrystal.mDropRow; }

void cf::ItemCrystalImpl::setCylinder(CItemData* item, u32 cylinder) { item->mCylinder.mIsCylinder = cylinder; }

u32 cf::ItemCrystalImpl::isCylinder(CItemData* item) { return item->mCylinder.mIsCylinder; }

void cf::ItemCrystalImpl::setEnemyId(CItemData* item, u16 id) { item->mCylinder.mEnemyId = id; }

u32 cf::ItemCrystalImpl::getEnemyId(CItemData* item) { return item->mCylinder.mEnemyId; }

void cf::ItemCrystalImpl::setState(CItemData* item, u32 state) { item->mAttr.mState = state; }

u32 cf::ItemCrystalImpl::getState(CItemData* item) { return item->mAttr.mState; }

u32 cf::ItemCrystalImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

void cf::ItemCrystalImpl::setSlotSkillValue(CItemData* item, u32 idx, u16 value) {
    item->mCrystal.mSkillValues[idx] = value;
}

u32 cf::ItemCrystalImpl::getSlotSkillValue(CItemData* item, u32 idx) { return item->mCrystal.mSkillValues[idx]; }

u32 cf::ItemCrystalImpl::getSlotSkillGroup(CItemData* item, u32 idx) {
    return item->mCrystal.mSkills[idx].mGroup;
}

u32 cf::ItemCrystalImpl::getSlotSkillId(CItemData* item, u32 idx) {
    return item->mCrystal.mSkills[idx].mId;
}

void cf::ItemCrystalImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemCrystalImpl::getSize() { return 28; }

void cf::ItemCrystalImpl::setSlotSkill(CItemData* item, int index, u16 value) {
    CItemSlotFlags* p = &item->mCrystal.mSkills[index];
    p->mId = value;
    p->mGroup = getSkillIdGroup(value);
}

u32 cf::ItemEquipImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

// Takes all gems out. The character who wears the item gets its skills worked out again.
inline void CItemData::clearSlotGems() {
    for (s32 i = 0; i < mCount; i++) {
        if (getSlotGemId(i) != -1 && i < mCount) {
            mEntries[i] = -1;
            memset(&mGems[i], 0, sizeof(mGems[i]));
            s32 r = cf::CtrlObjectParamWork::findCharByItem(this);
            if (r > 0) {
                cf::CtrlObjectParamWork::getCharEntry((u16)r)->collectGems();
            }
        }
    }
}

void cf::ItemEquipImpl::clearSlotGems(CItemData* item) {
    (item)->clearSlotGems();
}

// Puts the gem number `value` of the item block into a slot, together with a copy of it; -1 empties the slot. The
// character who wears the item gets its skills worked out again.
void cf::ItemEquipImpl::setSlotGemId(CItemData* data, int index, s16 value) {
    if (index < (data)->mCount) {
        (data)->mEntries[index] = value;
        if (value != -1) {
            CItemData* rec = nullptr;
            s16 v = 0;
            if (index < (data)->mCount) {
                v = (data)->mEntries[index];
            }
            if (v != -1) {
                rec = CItemBlock::getKindItem(ITEM_KIND_GEM, v);
                if (rec->mBits == 0) rec = nullptr;
            }
            if (rec != nullptr) {
                CItemRec* r = rec->getImpl()->getSlotGem(rec, 0);
                CItemRec* dst = &data->mGems[index];
                dst->mBits = r->mBits;
                dst->mSlotBits = r->mSlotBits;
            }
        } else {
            memset(&data->mGems[index], 0, 8);
        }
        s32 c = CtrlObjectParamWork::findCharByItem(data);
        if (c > 0) {
            CtrlObjectParamWork::getCharEntry((u16)c)->collectGems();
        }
    }
}

u32 cf::ItemEquipImpl::getSlotGemId(const CItemData* item, int idx) {
    const CItemData* obj = item;
    s16 result = 0;
    if (idx < obj->mCount) result = obj->mEntries[idx];
    return result;
}

u32 cf::ItemEquipImpl::getSlotSkillId(CItemData* item, u32 idx) {
    return (item)->mGems[idx].mSlot.mId;
}

void cf::ItemEquipImpl::setEquipPart(CItemData* item, u32 part) { (item)->mEquipPart = part; }

u8 cf::ItemEquipImpl::getEquipPart(CItemData* item) { return (item)->mEquipPart; }

void cf::ItemEquipImpl::setSlotNum(CItemData* item, u32 num) { (item)->mCount = num; }

u16 cf::ItemEquipImpl::getSlotNum(const CItemData* item) { return (item)->mCount; }

CItemRec* cf::ItemEquipImpl::getSlotGem(CItemData* item, u32 idx) { return &(item)->mGems[idx]; }

void cf::ItemEquipImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemEquipImpl::getSize() { return 52; }

u32 cf::ItemConsImpl::getAddableNum(CItemData* item) { return 99 - item->mNum; }

void cf::ItemConsImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemConsImpl::getSize() { return 8; }

u32 cf::ItemDummyImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

void cf::ItemDummyImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemDummyImpl::getSize() { return 8; }

CItemFour sBoxItems;
CItemFour sStolenItems;
