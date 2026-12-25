
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include "kyoshin/cf/CItem.hpp"
#include "monolib/device/CDeviceSC.hpp" // CDeviceSC::getLanguage
#include "kyoshin/CUIWindowManager.hpp"
#include "monolib/math/Random.hpp"
#include "monolib/util/MemManager.hpp"
#include <algorithm>
#include "kyoshin/cf/CtrlObjectParam.hpp"
// Forward declarations for item-related classes
struct CItemData;
struct CItemData;

CItemBlock* spItemBlock;

// The tables stand where their first users need them: that gives the order of .data and .sdata.
const char* sItemNameColumnA = "name";
const char* sItemNameColumnB = "qst_name";

// Sum the party inventory counts for two item kinds, read six BDAT
// probability/entry columns, weight-adjust them, then roll a weighted
// random item index (3..1) for the box contents. Returns the rolled index
// (0 when nothing is rolled).
s32 rollBoxContents(u32 row, u32 flag) {
    s32 sum1 = 0;
    for (s32 i = 0; i < 3; i++) {
        if (cf::CfGameManager::playerHasSkillId(i, 0x92) != 0) {
            sum1 += cf::CfGameManager::sumPlayerSkillValues(i, 0x92);
        }
    }
    s32 sum2 = 0;
    for (s32 i = 0; i < 3; i++) {
        if (cf::CfGameManager::playerHasSkillId(i, 0x94) != 0) {
            sum2 += cf::CfGameManager::sumPlayerSkillValues(i, 0x94);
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
    if (flag != 0) {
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

int getItemRankValue(u16 skillId) {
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

void CItemRec::packFromBdat(u32 itemId, u16 skillId, u32 enabled, u32 rank) {
    CItemRec* rec = this;
    if (skillId == 0) {
        memset(rec, 0, 8);
        return;
    }
    rec->mWord.mId = itemId;
    rec->mSlot.mId = skillId;
    rec->mSlot.mRank = getItemRankValue(skillId);
    rec->mWord.mRank = rank;
    rec->mSlot.mEnabled = enabled;

    // Default value from the fixed column; empty -> random in the rank's
    // [lower, upper] range from the skill table.
    BdatHeader* skillTable = ::cf::CfBdat::spBtlSkillListFileData;
    u32 val = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "percent", itemId).b;
    if (val == 0) {
        u8 lo = getBdatStringColumnValue(skillTable, sItemNameTableA[rec->mWord.mRank], skillId).b;
        u8 hi = getBdatStringColumnValue(skillTable, sItemNameTableB[rec->mWord.mRank], skillId).b;
        val = (u32)ml::math::mtRand(lo, hi + 1);
    }
    rec->mWord.mValue = val;
    rec->mWord.mRate = getBdatStringColumnValue(skillTable, sItemNameTableC[rec->mWord.mRank], skillId).b;
}

const char* sItemNameTableA[7] = {"", "lower_E", "lower_D", "lower_C", "lower_B", "lower_A", "lower_S"};
const char* sItemNameTableB[7] = {"", "upper_E", "upper_D", "upper_C", "upper_B", "upper_A", "upper_S"};
const char* sItemNameTableC[7] = {"", "percent_E", "percent_D", "percent_C", "percent_B", "percent_A", "percent_S"};
CItemSlotSizeRange sItemSlotSizeRange[4] = {{20, 30}, {32, 40}, {80, 90}, {92, 99}};
char* sItemSingleColumn = "jwl_skill1";

// Category-driven item-name refresh on an inventory slot (52-byte CItemData):
// clear the count, then re-derive it from the BDAT name column when the
// packed word's family id and category select a valid handle.

// name-guess, stripped. Evidence: its two names stand in the string pool in front of those of the functions below.
void CItem_lookupItemIdColumns(BdatHeader* h, u32 row) {
    getBdatStringColumnValue(h, "itemID", row);
    getBdatStringColumnValue(h, "rankType", row);
}

// ITM itemList lookups by item id: the item's per-category row ("itemID",
// 0 for the empty id) and its rank type.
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

// Resolve an item entry to its record: bounds-check idx against the u8
// count at 0x30, fetch the s16 entry (out-of-range leaves 0, which is
// still looked up), map entry value -1 to no record.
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
        // A record whose packed word is empty counts as no record.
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
    if (CItem_isKindState(kind, this, ITEM_KIND_CRYSTAL, 2)) return &sDropCrystal;
    if (CItem_isKindState(kind, this, ITEM_KIND_CRYSTAL, 3)) return &sPurifyCrystal;
    if (CItem_isKindState(kind, this, ITEM_KIND_GEM, 3)) return &sPurifyKessyou;
    return sTable[kind];
}

u32 cf::ItemImpl::getRank(CItemData* item) { return item->mWord.mCat; }

void cf::ItemImpl::setRank(CItemData* item, u32 rank) {
    item->mWord.mCat = rank;
}

// Resolve the family BDAT handle for rec's packed record and look up the
// caller-supplied column for the record's row id (bits 16-26).
u32 CItemData::lookupBdatCol(const char* colName) {
    u16 kind, row;
    BdatHeader* h = getItemFamilyBdat(mBits >> 20, &kind, &row);
    return getBdatStringColumnValue(h, colName, (mBits >> 5) & 0x7FF).w;
}

const char* cf::ItemDummyImpl::getName(CItemData* item) {
    return "";
}

const char* cf::ItemDummyImpl::getQuestName(CItemData* item) { return ""; }

const char* cf::ItemConsImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sItemNameColumnA;
    u16 a, b;
    BdatHeader* h = getItemFamilyBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Name of a quest item, "" for none. mBits is read again after the call.
const char* cf::ItemConsImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sItemNameColumnB;
    u16 a, b;
    BdatHeader* h = getItemFamilyBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Same as CItemRec_lookup8C but using the sItemNameColumnA column pointer.
const char* cf::ItemEquipImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sItemNameColumnA;
    u16 a, b;
    BdatHeader* h = getItemFamilyBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Item-name resolver gated on the packed word's category: only kind 2
// resolves through the BDAT lookup; everything else falls straight back to
// the default item-name string.
const char* cf::ItemEquipImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* result;
    if (((v >> 16) & 0xF) == ITEM_KIND_WEAPON) {
        const char* col = sItemNameColumnB;
        u16 kind, row;
        BdatHeader* h = getItemFamilyBdat(v >> 20, &row, &kind);
        u32 bits = rec->mBits;
        const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
        result = "";
        if (s) result = s;
    } else {
        result = "";
    }
    return result;
}

// Build the sort scratch buffer for rec: lazily zero the shared buffer,
// then collect the per-category impl counts (vtable slots 0x4C/0x80/0x78/
// 0x08) plus the packed mAttrBits bits and hand them to buildCrystalName.
const char* cf::ItemCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 grade = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec), (u16)enemyId, grade, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

u32 cf::ItemImpl::getEnemyId(CItemData* item) { return 0; }

u32 cf::ItemImpl::isCylinder(CItemData* item) { return 0; }

u32 cf::ItemImpl::getSlotSkillId(CItemData* item, u32 idx) { return 0; }

// Crystals have no quest name: fall back to the built display name.
const char* cf::ItemCrystalImpl::getQuestName(CItemData* item) { return getName(item); }

// Lazy-init the shared sort scratch buffer, then collect the per-category
// impl counts (vtable slots 0x4C/0x80/0x78/0x08) plus the packed mAttrBits
// bits and hand them to buildCrystalName. Same shape as CItem_sortBuf but with
// its own guard/buffer pair.
const char* cf::ItemDropCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 grade = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec),
                  (u16)enemyId, grade, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

const char* cf::ItemPurifyCrystalImpl::getName(CItemData* rec) {
    static ml::FixStr<64> sName;
    u32 skillId = rec->getImpl()->getSlotSkillId(rec, 0);
    u32 cylinder = rec->getImpl()->isCylinder(rec);
    u32 grade = (rec->mAttrBits >> 2) & 0x3F;
    u32 enemyId = rec->getImpl()->getEnemyId(rec);
    buildCrystalName(sName, rec->mAttrBits & 3,
                  (u16)rec->getImpl()->getRank(rec),
                  (u16)enemyId, grade, (u16)cylinder, (u16)skillId);
    return sName.c_str();
}

// Byte-identical twin of CItemRec_lookup88 (same column pointer).
const char* cf::ItemKessyouImpl::getName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sItemNameColumnA;
    u16 a, b;
    BdatHeader* h = getItemFamilyBdat(v >> 20, &b, &a);
    u32 bits = rec->mBits;
    const char* s = getBdatStringColumnValue(h, col, (bits >> 5) & 0x7FF).str;
    const char* result = "";
    if (s) result = s;
    return result;
}

// Same as CItemRec_lookup88 but using the sItemNameColumnB column pointer.
const char* cf::ItemKessyouImpl::getQuestName(CItemData* rec) {
    u32 v = rec->mBits;
    const char* col = sItemNameColumnB;
    u16 a, b;
    BdatHeader* h = getItemFamilyBdat(v >> 20, &b, &a);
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

// Set up a weapon or armour piece: empty its gem slots, recount them, then
// fill the gem records from the family's "jwl_skill1".. columns (three for a
// weapon, one for armour).
void cf::ItemEquipImpl::setup(CItemData* item) {
    for (u16 i = 0; i < ARRAY_SIZE(item->mEntries); i++) {
        item->mEntries[i] = -1;
    }
    item->reCount();
    if (item->mWord.mId != 0) {
        s32 idx = strlen(sItemSingleColumn) - 1;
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
                char* col = sItemSingleColumn;
                col[idx] = '1' + i;
                BdatValue t = getBdatStringColumnValue(handle, col, row);
                if (t.h != 0) {
                    item->mGems[i].packFromBdat(t.h, CItem_getMasterItemId(t.h), 1, CItem_getMasterRank(t.h));
                }
            }
        }
    }
}

// Refresh an item slot from its BDAT row (same family as CItem_refRow2):
// resolve the family's kind/row ids, refresh the +0x16 name byte and the
// mAttrBits name bits, roll a random amount for the impl state (setRank), then
// build a shuffled 8-entry slot table (slot ids offset by the category's
// base, shuffled via mtRand pairs) and hand the first four entries to
// setSlotSkill/setSlotSkillValue with a per-entry random amount in [min, max).
void cf::ItemCrystalImpl::setup(CItemData* rec) {
    u16 tbl[0x100];  // only the first 8 are used
    BdatValue crystalType;  // 0x20
    BdatValue element;  // 0x1c
    BdatValue lowRank;  // 0x18
    BdatValue highRank;  // 0x14
    BdatValue elementValue;  // 0x10
    BdatValue skillMax;  // 0x0c
    u16 kind;   // 0x0a
    u16 row;    // 0x08
    BdatHeader* handle = getItemFamilyBdat(rec->mBits >> 20, &kind, &row);
    crystalType = getBdatStringColumnValue(handle, "crs_type", row);
    u32 type = crystalType.b;
    rec->mBody[0xE] = (u8)type;
    element = getBdatStringColumnValue(handle, "atr_type", row);
    rec->mAttr.mAtr = element.b;
    lowRank = getBdatStringColumnValue(handle, "rank_type_low", row);
    u32 low = lowRank.b;
    highRank = getBdatStringColumnValue(handle, "rank_type_up", row);
    u32 high = highRank.b;
    u32 rnd;
    if (low != high) {
        rnd = (u16)ml::math::mtRand(low, high + 1);
    } else {
        rnd = low;
    }
    rec->getImpl()->setRank(rec, (u16)rnd);
    elementValue = getBdatStringColumnValue(handle, "atr_type", row);
    u32 elementId = elementValue.b;
    skillMax = getBdatStringColumnValue(handle, "skill_max", row);
    u32 rnd2 = (u16)ml::math::mtRand(1, skillMax.b + 1);
    u32 idx = (type == 2) ? 2 : 0;
    if (ml::math::mtRand(100) < 25) idx++;
    u8 min = sItemSlotSizeRange[idx].min;
    u8 max = sItemSlotSizeRange[idx].max;
    s32 slot = 0;
    s32 total = 0;
    // A switch changes the code.
    if (elementId == cf::ELEMENT_FIRE) {
        slot = 1; total = 8;
    } else if (elementId == cf::ELEMENT_WATER) {
        slot = 0x11; total = 0x18;
    } else if (elementId == cf::ELEMENT_ELECTRIC) {
        slot = 0x21; total = 0x28;
    } else if (elementId == cf::ELEMENT_ICE) {
        slot = 0x31; total = 0x38;
    } else if (elementId == cf::ELEMENT_WIND) {
        slot = 0x41; total = 0x48;
    } else if (elementId == cf::ELEMENT_EARTH) {
        slot = 0x51; total = 0x58;
    }
    s32 count = total - slot;
    for (s32 i = 0; i <= count; i++) {
        tbl[i] = (u16)(slot + i);
    }
    for (s32 i = 0; i <= count; i++) {
        u32 a = ml::math::mtRand(count + 1);
        u32 b = ml::math::mtRand(count + 1);
        u16 swapped = tbl[a];
        tbl[a] = tbl[b];
        tbl[b] = swapped;
    }
    for (s32 i = 0; i < 4; i++) {
        if (i < (s32)rnd2) {
            u16 slotId = tbl[i];
            u32 rnd3 = (min < max) ? (u32)ml::math::mtRand(min, max) : max;
            rec->getImpl()->setSlotSkill(rec, i, slotId);
            rec->getImpl()->setSlotSkillValue(rec, i, (u16)rnd3);
        } else {
            rec->getImpl()->setSlotSkill(rec, i, 0);
            rec->getImpl()->setSlotSkillValue(rec, i, 0);
        }
    }
}

void cf::ItemImpl::setSlotSkill(CItemData* item, int idx, u16 id) {}

void cf::ItemImpl::setSlotSkillValue(CItemData* item, u32 idx, u16 value) {}

u8 cf::ItemCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// Refresh an item slot from its BDAT row: query the per-category impl state
// (getEnemyId/setRank/setCylinder), clear the u16 at +0x10, set the +0x16 byte, pack the
// +0x6D name byte into mAttrBits, then derive two u16 halfword columns
// (+0xA9/+0xB0) and a slot-size roll: a boolean plus a 25% chance picks a
// (min, max) pair from the sItemSlotSizeRange table, and each of the two
// halfword entries is initialized via setSlotSkill/setSlotSkillValue with a random amount in
// [min, max) (halved for the second entry).
void cf::ItemDropCrystalImpl::setup(CItemData* rec) {
    u16 halfs[2];
    u32 word = rec->mBits;
    BdatHeader* handle = ::cf::CfBdat::spItmDropCrystalListFileData;
    u32 row = (word >> 5) & 0x7FF;
    u32 n = rec->getImpl()->getEnemyId(rec);
    rec->mCrystal.mDropRow = 0;
    BdatValue rankColumn = getBdatStringColumnValue(handle, "rank", row);
    rec->getImpl()->setRank(rec, rankColumn.b);
    BdatValue cylinder = getBdatStringColumnValue(handle, "cylinder", row);
    rec->getImpl()->setCylinder(rec, cylinder.b);
    rec->mBody[0xE] = 1;
    BdatValue element = getBdatStringColumnValue(handle, "atr_type", row);
    rec->mAttr.mAtr = element.b;
    // Read again, the result is not used.
    getBdatStringColumnValue(handle, "atr_type", row);
    BdatValue skill1 = getBdatStringColumnValue(handle, "skill1", row);
    halfs[0] = (u16)skill1.b;
    BdatValue skill2 = getBdatStringColumnValue(handle, "skill2", row);
    halfs[1] = (u16)skill2.b;
    BdatValue named = getBdatStringColumnValue(::cf::CfBdat::spCurBtlEneListFileData, "named", (u16)n);
    // Row of sItemSlotSizeRange: 2 or 3 for a named enemy, else 0 or 1. From there on n is the maximum.
    n = named.b != 0 ? 2 : 0;
    if (ml::math::mtRand(100) < 25) n++;
    // halfs[i] in place of the pointer changes the code.
    u16* hp = halfs;
    u8 min = sItemSlotSizeRange[n].min;
    n = sItemSlotSizeRange[n].max;
    for (s32 i = 0; i < 4; i++, hp++) {
        // For i of 2 and 3 *hp lies behind the array: retail tests it before i, and never uses it.
        if (*hp != 0 && i < 2) {
            u16 rnd = (min < n) ? ml::math::mtRand(min, n) : n;
            rec->getImpl()->setSlotSkill(rec, i, *hp);
            if (i == 1) {
                rec->getImpl()->setSlotSkillValue(rec, i, rnd / 2);
            } else {
                rec->getImpl()->setSlotSkillValue(rec, i, rnd);
            }
        } else {
            rec->getImpl()->setSlotSkill(rec, i, 0);
            rec->getImpl()->setSlotSkillValue(rec, i, 0);
        }
    }
}

void cf::ItemImpl::setCylinder(CItemData* item, u32 cylinder) {}

u8 cf::ItemDropCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// One of the four u16 slot flag words at CItemData+0x08.

// Prepare an item slot for use: force a non-zero family/row id, clear the
// slot flag word, refresh the per-category impl state (setRank/setCylinder), re-derive
// the item-name byte from BDAT (column +0x6D), pack the id into mCylinder,
// then re-rank the four u16 slot flags (clear the 12-bit id, store the
// getItemRankValue rank).
void cf::ItemPurifyCrystalImpl::setup(CItemData* rec) {
    u32 word = rec->mBits;
    BdatHeader* handle = ::cf::CfBdat::spBtlSkillListFileData;
    u32 v = (word >> 5) & 0x7FF;
    if (v == 0) v = 1;
    rec->mCrystal.mDropRow = 0;
    rec->getImpl()->setRank(rec, 1);
    rec->getImpl()->setCylinder(rec, 1);
    rec->mBody[0xE] = 1;
    BdatValue element = getBdatStringColumnValue(handle, "atr_type", (u16)v);
    rec->mAttr.mAtr = element.b;
    rec->mCylinder.mEnemyId = v;
    CItemSlotFlags* slots = rec->mCrystal.mSkills;
    for (int i = 0; i < 4; i++) {
        slots[i].mId = 0;
        slots[i].mRank = getItemRankValue(0);
    }
}

u8 cf::ItemPurifyCrystalImpl::getCrystalType(CItemData* item) { return item->mCrystal.mCrystalType; }

// Pack the family/row ids into the slot word and refresh the per-index u16
// record flags for a CItemData slot. When the row is 0, also refresh the
// item name from BDAT (column +0x6D of the default-name handle).
void cf::ItemPurifyCrystalImpl::setSlotSkill(CItemData* obj, int index, u16 value) {
    if (value != 0 && index == 0) {
        obj->mWord.mId = value;
        obj->mWord.mRow = value;

        // Read the MSB of the BDAT result; the union keeps the call result
        // on the stack (big-endian b[0] is the high byte).
        BdatValue element = getBdatStringColumnValue(::cf::CfBdat::spBtlSkillListFileData, "atr_type", value);
        obj->mAttr.mAtr = element.b;
    }

    CItemSlotFlags* slot = &obj->mCrystal.mSkills[index];
    slot->mId = value;
    slot->mRank = getItemRankValue(value);
}

// Refresh the item-slot word of rec: re-derive the item-name id from BDAT
// (column +0x4A) when the family id is non-zero, pack it into bits 5-15,
// refresh the per-category impl state via setRank, then rebuild the 8-byte
// record at mBody (memset when family is 0, else via CItemRec_packFromBdat with
// the +0x4A/+0x51 column values).
void cf::ItemKessyouImpl::setup(CItemData* rec) {
    rec->mWord.mRow = CItem_itemRowOf(rec->mWord.mId);
    rec->getImpl()->setRank(rec, CItem_rankTypeOf(rec->mWord.mId));
    u32 family = rec->mWord.mId;
    if (family == 0) {
        memset(&rec->mBody, 0, 8);
    } else {
        rec->mGem.packFromBdat(family, CItem_itemRowOf(family), 0,
                              CItem_rankTypeOf(family));
    }
}

void cf::ItemPurifyKessyouImpl::setup(CItemData* obj) {
    if (obj->getItemCat() == 0) {
        obj->mWord.mCat = 1;
    }
    obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mCat);
}

void cf::ItemPurifyKessyouImpl::setRank(CItemData* obj, u32 val) {
    obj->mWord.mCat = val;
    return obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mCat);
}

void cf::ItemPurifyKessyouImpl::setSkillId(CItemData* obj, u16 val) {
    obj->mWord.mRow = val;
    return obj->mGem.packFromBdat(obj->mWord.mId, obj->mWord.mRow, 0, obj->mWord.mCat);
}

// Map an item category (0-15) to the record stride used by CItemBlock::getKindList's
// kind table: 2/4-8 -> 52 (0x34), 9 -> 28 (0x1c), 3 -> 16 (0x10), else 8.
int getItemKindSize(u32 v) {
    int rank;
    switch ((u16)v) {
        case ITEM_KIND_NONE: rank = 0; break;
        case ITEM_KIND_WEAPON: case ITEM_KIND_HEAD: case ITEM_KIND_BODY: case ITEM_KIND_ARM: case ITEM_KIND_WAIST:
        case ITEM_KIND_LEGG: rank = 2; break;
        case ITEM_KIND_CRYSTAL: rank = 3; break;
        case ITEM_KIND_GEM: rank = 4; break;
        default: rank = 1; break;
    }
    int size = 8;
    if (rank == 1) return 8;
    switch (rank) {
    case 2: size = 0x34; break;
    case 3: size = 0x1c; break;
    case 4: size = 0x10; break;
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

// Copy an item record to dst, sized by the category recorded in the source
// word's bits 16-19 (getItemKindSize maps the category to the record stride).
CItemData* CItemData::copyRecordByCat(const CItemData* src) {
    u32 w = src->mBits;
    int size = getItemKindSize((u16)((w >> 16) & 0xF));
    memcpy(this, src, size);
    return this;
}

// Assign an item record: copy only the category-sized prefix of the source
// (getItemKindSize maps the category to the record stride).
CItemData& CItemData::operator=(const CItemData& other) {
    memcpy(this, &other, getItemKindSize(other.mWord.mKind));
    return *this;
}

// Dispatch to the per-category impl's setRank with the rank.
void CItemData::setRank(u32 rank) {
    getImpl()->setRank(this, rank);
}

// Reset the global item block: free any previous allocation, then allocate
// a fresh 0x12120-byte block from MEM2 and zero it.
void CItemBlock::create() {
    if (spItemBlock != nullptr) {
        operator delete(spItemBlock);
        spItemBlock = nullptr;
    }
    u32 size = 0x12120;
    spItemBlock = static_cast<CItemBlock*>(::operator new(size, mtl::MemManager::getHandleMEM2()));
    memset(spItemBlock, 0, size);
}

// Release the global item block: frees spItemBlock and nulls it.
// name-guess: not a destructor (no this); sibling of CItemBlock::setMoney.
void CItemBlock::destroy() {
    if (spItemBlock != nullptr) {
        operator delete(spItemBlock);
        spItemBlock = nullptr;
    }
}

// The party's money, at most 999999999.
void CItemBlock::setMoney(u32 value) {
    u32 idx = 999999999u;
    if (value <= 999999999u) {
        idx = value;
    }
    CItemBlock* blk = spItemBlock;
    blk->mMoney = idx;
}

// The sum has 64 bits, so it can not wrap.
void CItemBlock::addMoney(u32 value) {
    unsigned long long sum = (unsigned long long)spItemBlock->mMoney + value;
    if (sum > 999999999ULL)
        sum = 999999999ULL;
    setMoney((u32)sum);
}

u32 CItemBlock::getMoney() { return spItemBlock->mMoney; }

u16 sItemFamFlagTable[6] = {3, 5, 6, 7, 8, 0xB};

// Enable/disable the family flag for kind v: set (or clear) bit (1<<v) in
// the word at block+0x12108 when v matches one of the six u16 entries of
// sItemFamFlagTable. Clearing is unconditional.
void CItemBlock::setFamilyFlag(u32 v, u32 set) {
    if (v < 1) return;
    if (v > 0xb) return;
    u32 bit = 1u << v;
    if (set != 0) {
        for (int i = 0; i < 6; i++) {
            if (v == sItemFamFlagTable[i]) spItemBlock->mFamilyFlags |= bit;
        }
    } else {
        spItemBlock->mFamilyFlags &= ~bit;
    }
}
// Set or clear the family flag for kind v: set (or clear) bit (1<<v) in the
// word at block+0x1210C (kind 2) or the u16 at block+0x12114/0x12116/
// 0x12118/0x1211A/0x1211C (kinds 4-8). Returns 1 when the operation changed
// the flag's state (set path: the bit was clear; clear path: it was set),
// 0 for an out-of-range kind or an invalid flag id.
u32 CItemBlock::setKindFlag(u32 v, u32 set, u32 kind) {
    u32 result = 0;
    if (1 <= v && v <= 0xb) {
        u32 bit = 1u << v;
        if (set != 0) {
            if (kind == ITEM_KIND_WEAPON) {
                if ((spItemBlock->mKind2Members & bit) == 0) result = 1;
                spItemBlock->mKind2Members |= bit;
            } else if (kind == ITEM_KIND_HEAD) {
                if ((spItemBlock->mKind4Members & bit) == 0) result = 1;
                spItemBlock->mKind4Members |= bit;
            } else if (kind == ITEM_KIND_BODY) {
                if ((spItemBlock->mKind5Members & bit) == 0) result = 1;
                spItemBlock->mKind5Members |= bit;
            } else if (kind == ITEM_KIND_ARM) {
                if ((spItemBlock->mKind6Members & bit) == 0) result = 1;
                spItemBlock->mKind6Members |= bit;
            } else if (kind == ITEM_KIND_WAIST) {
                if ((spItemBlock->mKind7Members & bit) == 0) result = 1;
                spItemBlock->mKind7Members |= bit;
            } else if (kind == ITEM_KIND_LEGG) {
                if ((spItemBlock->mKind8Members & bit) == 0) result = 1;
                spItemBlock->mKind8Members |= bit;
            }
        } else {
            if (kind == ITEM_KIND_WEAPON) {
                if ((spItemBlock->mKind2Members & bit) != 0) result = 1;
                spItemBlock->mKind2Members &= ~bit;
            } else if (kind == ITEM_KIND_HEAD) {
                if ((spItemBlock->mKind4Members & bit) != 0) result = 1;
                spItemBlock->mKind4Members &= ~bit;
            } else if (kind == ITEM_KIND_BODY) {
                if ((spItemBlock->mKind5Members & bit) != 0) result = 1;
                spItemBlock->mKind5Members &= ~bit;
            } else if (kind == ITEM_KIND_ARM) {
                if ((spItemBlock->mKind6Members & bit) != 0) result = 1;
                spItemBlock->mKind6Members &= ~bit;
            } else if (kind == ITEM_KIND_WAIST) {
                if ((spItemBlock->mKind7Members & bit) != 0) result = 1;
                spItemBlock->mKind7Members &= ~bit;
            } else if (kind == ITEM_KIND_LEGG) {
                if ((spItemBlock->mKind8Members & bit) != 0) result = 1;
                spItemBlock->mKind8Members &= ~bit;
            }
        }
    }
    return result;
}

u32 CItemBlock::testKindFlag(u32 v, u32 kind) {
    if (1 <= v && v <= 0xb) {
        u32 bit = 1u << v;
        if (kind == ITEM_KIND_WEAPON) {
            return (spItemBlock->mKind2Members & bit) != 0;
        }
        if (kind == ITEM_KIND_HEAD) {
            return (spItemBlock->mKind4Members & bit) != 0;
        }
        if (kind == ITEM_KIND_BODY) {
            return (spItemBlock->mKind5Members & bit) != 0;
        }
        if (kind == ITEM_KIND_ARM) {
            return (spItemBlock->mKind6Members & bit) != 0;
        }
        if (kind == ITEM_KIND_WAIST) {
            return (spItemBlock->mKind7Members & bit) != 0;
        }
        if (kind == ITEM_KIND_LEGG) {
            return (spItemBlock->mKind8Members & bit) != 0;
        }
        return 0;
    }
    return 0;
}

// Count the non-empty sub-slots of the item block for the given kind: kind 3
// counts the party member's occupied gem owners (8 per member); other kinds use CItemBlock::testKindFlag's family-flag lookup
// for each of the 11 slots.
s32 CItemBlock::getSlotCount(u32 kind) {
    s32 count = 0;
    for (u32 i = 1; i <= 11; i++) {
        if (kind == ITEM_KIND_GEM) {
            for (int j = 0; j < 8; j++) {
                CItemGemOwner* owner = getGemOwner(i, j);
                if (owner->mSlot > 0) count++;
            }
        } else if (testKindFlag(i, kind) != 0) {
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

__declspec(noinline) CItemData* CItemBlock::getKindSlot(s32 kind, u32 idx, u32 sub) {
    if (idx - 1 > 0xa) return nullptr;
    switch (kind) {
    case ITEM_KIND_WEAPON: return &spItemBlock->mKind2[idx + 0x96];
    case ITEM_KIND_HEAD: return &spItemBlock->mKind4[idx + 0x96];
    case ITEM_KIND_BODY: return &spItemBlock->mKind5[idx + 0x96];
    case ITEM_KIND_ARM: return &spItemBlock->mKind6[idx + 0x96];
    case ITEM_KIND_WAIST: return &spItemBlock->mKind7[idx + 0x96];
    case ITEM_KIND_LEGG: return &spItemBlock->mKind8[idx + 0x96];
    case ITEM_KIND_GEM: return (CItemData*)spItemBlock->mCharKind3[sub + (idx - 1) * 8];
    }
    return nullptr;
}

// Gem owner record for party member a, sub-slot b.
CItemGemOwner* CItemBlock::getGemOwner(u32 pcId, u32 slot) {
    return &spItemBlock->mGemOwners[slot + (pcId - 1) * 8];
}

// Increment the shared slot counter (block+0x12110) by x, then clamp it to 30.
void CItemBlock::addSlotCount(u32 x) {
    spItemBlock->mSlotCount += x;
    u32 v = spItemBlock->mSlotCount;
    spItemBlock->mSlotCount = v > 30 ? 30 : v;
}

void CItemBlock::clearSlotCount() {
    // Clear the two per-slot counters in the global item block
    // (spItemBlock + 0x12110 / 0x12108).
    spItemBlock->mSlotCount = 0;
    spItemBlock->mFamilyFlags = 0;
}

// Whether the bit `v` of mFamilyFlags is set.
static inline u32 testFamilyFlag(u32 v) {
    if (v >= 1 && v <= 0xb) {
        return (spItemBlock->mFamilyFlags & (1 << v)) != 0;
    }
    return 0;
}

u8* CItemBlock::getKindList(u32 kind, s32* outCount, s32* outStride) {
    void* result = nullptr;

    getGameFlag(0x80c);

    *outCount = 0;

    // Ten more places for each bit of mFamilyFlags.
    for (int i = 1; i <= 11; i++) {
        if (testFamilyFlag(i)) {
            *outCount += 10;
        }
    }

    // Clamp the shared counter (block+0x2110) down to 30.
    u32 cnt = spItemBlock->mSlotCount;
    spItemBlock->mSlotCount = cnt > 30 ? 30 : cnt;

    CItemBlock* blk = spItemBlock;
    u32 add = blk->mSlotCount + 60;

    switch (kind) {
        case ITEM_KIND_WEAPON:
            *outStride = 52;
            result = blk->mKind2;
            *outCount += add;
            break;
        case ITEM_KIND_HEAD:
            *outStride = 52;
            result = blk->mKind4;
            *outCount += add;
            break;
        case ITEM_KIND_BODY:
            *outStride = 52;
            result = blk->mKind5;
            *outCount += add;
            break;
        case ITEM_KIND_ARM:
            *outStride = 52;
            result = blk->mKind6;
            *outCount += add;
            break;
        case ITEM_KIND_WAIST:
            *outStride = 52;
            result = blk->mKind7;
            *outCount += add;
            break;
        case ITEM_KIND_LEGG:
            *outStride = 52;
            result = blk->mKind8;
            *outCount += add;
            break;
        case ITEM_KIND_MATERIAL:
            *outStride = 8;
            result = blk->mKind11;
            *outCount += add;
            break;
        case ITEM_KIND_CRYSTAL:
            *outStride = 28;
            result = blk->mKind9;
            *outCount = 300;
            break;
        case ITEM_KIND_GEM:
            *outStride = 16;
            result = blk->mKind3;
            *outCount = 300;
            break;
        case ITEM_KIND_COLLECT:
            *outStride = 8;
            result = blk->mKind10;
            *outCount = 300;
            break;
        case ITEM_KIND_VALUABLE:
            *outStride = 8;
            result = blk->mKind12;
            *outCount = 200;
            break;
        case ITEM_KIND_ARTS:
            *outStride = 8;
            result = blk->mKind13;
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

u32 CItemBlock::countKindSlots(u16 kind) {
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

// Count the zero records in the item-block list for kind (stride-stepped),
// then subtract the randomizer result when the category is in [2,8].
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
        if (kind - 2 <= 6) {
            result -= getSlotCount(kind);
            if (result < 0) result = 0;
        }
    }
    return result;
}

// Find a free record in the item-block list for kind. For kinds 10-13 the
// search first prefers a family-matching record with room (mNum < 0x63):
// a matching record already fully used aborts with 0, otherwise the
// free-record search runs. For other kinds a record is only taken when the
// kind-2..8 randomizer has free capacity. The found record index is written
// to *pOut.
CItemData* CItemBlock::findFreeItem(u32 kind, s16* pOut, u32 family) {
    *pOut = -1;
    s32 count;
    s32 stride;
    u8* list = getKindList(kind, &count, &stride);
    if (list != nullptr) {
        // The casts to u16 are needed: `arg - 10 <= 3` changes the code.
        u32 flag = 0;
        if ((int)(u16)kind >= ITEM_KIND_COLLECT && (int)(u16)kind <= ITEM_KIND_ARTS) {
            flag = 1;
        }
        if (flag) {
            // Pass 1: prefer a family-matching record with capacity.
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (family == rec->mWord.mId && rec->mNum < 0x63) {
                    if (rec->mBits == 0) return nullptr;
                    *pOut = (s16)i;
                    return rec;
                }
            }
            // Pass 2: any zero record.
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (rec->mBits == 0) {
                    *pOut = (s16)i;
                    return rec;
                }
            }
        } else {
            if ((u32)(kind - 2) <= 6 && countEmpty(kind) == 0) return nullptr;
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

// Kind and row of an item id, and the table that the row belongs to. `v` is u32: the callers do not cut it.
BdatHeader* getItemFamilyBdat(u32 v, u16* outA, u16* outB) {
    BdatHeader* handle = ::cf::CfBdat::spItmItemListFileData;
    BdatValue itemType, itemId;
    itemType = getBdatStringColumnValue(handle, "itemType", v);
    *outA = itemType.h;
    itemId = getBdatStringColumnValue(handle, "itemID", v);
    *outB = itemId.h;
    BdatHeader* result = nullptr;
    switch (*outA) {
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
u16 getItemKindFromFamily(u16 family) {
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", family);
    return itemType.h;
}

// Row of an item id in the table of its kind, 0 for none.
u16 getItemNameIdFromFamily(u16 value) {
    BdatHeader* handle = ::cf::CfBdat::spItmItemListFileData;
    if (value != 0) {
        BdatValue itemId = getBdatStringColumnValue(handle, "itemID",
                                         value);
        return itemId.h;
    }
    return 0;
}

// Sum the +6 slot byte over every family-matching record in the item block
// list returned by CItemBlock::getKindList (list of 52-byte CItemData records).
u32 CItemBlock::getFamilyCount(u16 family) {
    u32 result = 0;
    if (family != 0) {
        s32 count, stride;
        BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", family);
        u8* list = getKindList(itemType.h, &count, &stride);
        if (list != nullptr) {
            for (s32 i = 0; i < count; i++) {
                CItemData* rec = (CItemData*)(list + i * stride);
                if (family == (rec->mBits >> 20)) {
                    result += rec->mNum;
                }
            }
        }
    }
    return result;
}

// Initialise an item slot record: resolve the kind/row ids for the family
// via getItemFamilyBdat, clear a kind-sized record, pack the family/kind/row
// ids into the record word, restore the u16 at +0x04, then dispatch on the
// kind to set the +0x06 count byte and refresh the category impl state.
void CItemData::initFromFamily(u32 family, u32 num) {
    u16 kind;
    u16 row;
    getItemFamilyBdat(family, &kind, &row);
    u16 age = mAge;
    CItem_clearRec(this, kind);
    SetIdent(family, kind, row);
    mAge = age;
    if (kind == ITEM_KIND_NULL) {
        mNum = (u8)num;
    } else if (kind == ITEM_KIND_WEAPON) {
        mNum = 1;
        getImpl()->setEquipPart(this, 6);
    } else if (kind >= ITEM_KIND_HEAD && kind <= ITEM_KIND_LEGG) {
        mNum = 1;
        u32 sub = 0;
        if (kind == ITEM_KIND_HEAD) {
            sub = 1;
        } else if (kind == ITEM_KIND_BODY) {
            sub = 2;
        } else if (kind == ITEM_KIND_ARM) {
            sub = 3;
        } else if (kind == ITEM_KIND_WAIST) {
            sub = 4;
        } else if (kind == ITEM_KIND_LEGG) {
            sub = 5;
        }
        getImpl()->setEquipPart(this, sub);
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

// Initialize a kind-9 item record: clear a size-9 record, pack the family/
// kind/row ids plus the byte-7 low flags, then refresh the impl state via
// the vtable methods at 0x58 and 0x0C and set the byte-7 rank bits to 4.
void CItemData::initKind9Rec(u16 id) {
    CItem_clearRec(this, 9);
    mAttr.mState = 3;
    SetIdent(0x610, 9, id);
    mNum = 1;
    getImpl()->setSkillId(this, id);
    getImpl()->setRank(this, 1);
    mAttr.mAtr = 4;
}

void cf::ItemImpl::setSkillId(CItemData* item, u16 id) {}

// Enable the family flag: set the byte-7 state bits to 1.
void CItemData::enableFamFlag(u32 family) {
    initFromFamily(family, 1);
    mAttr.mState = 1;
}

// Whether one record holds a number of the items (CItemData::field_06): kinds 10-13.
static inline bool isStackedKind(u32 kind) {
    bool isStacked = false;
    if (kind - 10 <= 3) isStacked = true;
    return isStacked;
}

// Create/locate an item record for the family id: when the +0xBD name column
// is in [0x0A, 0x0D] the record is located by family scan (falling back to a
// free record), otherwise a free record is found via CItemBlock::findFreeItem. The
// amount (*pOut2) and the record's per-kind rank fields are bumped, the
// record is (re)initialized via CItemData_initFromFamily, and kind-3 records get their
// +0x42 name byte re-derived through the impl vtable. Returns the record.
// Bump the rank field of every non-empty record of the item kinds 2..13.
static inline void CItem_bumpKindRanks() {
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

CItemData* CItemBlock::findOrCreateItem(u16 family, s16* pOutIndex, u32 num, u32* pOutAdded) {
    *pOutIndex = -1;
    *pOutAdded = 0;
    if (family == 0) return nullptr;
    BdatValue percent;
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", family);
    u32 flag = 0;
    if ((u32)(itemType.h - 10) <= 3) flag = 1;
    CItemData* result;
    if (flag) {
        result = findItemByFamily(family);
        if (result == nullptr) {
            result = findFreeItem(itemType.h, pOutIndex, family);
        }
    } else {
        result = findFreeItem(itemType.h, pOutIndex, family);
    }
    if (result != nullptr) {
        u32 count;
        if (flag) {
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
        CItem_bumpKindRanks();
        (result)->initFromFamily(family, count);
        result->mAge = 0;
    }
    if (result != nullptr) {
        result->getImpl()->setup(result);
        if (((result->mBits >> 16) & 0xF) == 3) {
            percent = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "percent", family);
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
CItemData* CItemBlock::addItem(u16 family, u32 num) {
    s16 index;
    u32 added;
    return findOrCreateItem(family, &index, num, &added);
}

// Find the first free (zero first-word) record in the item-block list for
// item's category. CItemBlock::getKindList writes the record count to a local and the
// stride into *pStride; on success *pOut receives the record index and the
// record address is returned. The stride is re-read every iteration.
CItemData* CItemData::findFreeRec(s32* pStride, s16* pOut) {
    CItemData* item = this;
    *pOut = -1;
    if (item == nullptr) return nullptr;
    s32 count;
    u8* list = CItemBlock::getKindList((item->mBits >> 16) & 0xF, &count, pStride);
    if (list != nullptr) {
        u32 cat = (item->mBits >> 16) & 0xF;
        if ((cat - 2) <= 6 && CItemBlock::countEmpty(cat) == 0) return nullptr;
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

// Look up the BDAT item-name id for the family, resolve the item-block list
// via CItemBlock::getKindList, and return the first 52-byte record whose packed word
// matches the family id (or 0 when nothing matches).
CItemData* CItemBlock::findItemByFamily(u32 family) {
    s32 count, stride;
    BdatValue itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", family);
    if (itemType.h == 0) return nullptr;
    u8* list = getKindList(itemType.h, &count, &stride);
    if (list != nullptr) {
        for (s32 i = 0; i < count; i++) {
            CItemData* rec = (CItemData*)(list + i * stride);
            if (family == (rec->mBits >> 20)) return rec;
        }
    }
    return nullptr;
}

// Compact the item-block list: allocate a stride*count scratch buffer, copy
// every non-empty record forward, record the destination index of each
// copied slot in out (all other out entries stay -1), then copy the
// compacted list back over the original.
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

int compareItemAge(CItemData* const& a, CItemData* const& b) {
    return a->mAge < b->mAge;
}

// Compact the per-kind record ages (mAge: 0 for a new record, bumped on
// every older record when an item is added): collect the non-empty records
// from CItemBlock::getKindList's list into a scratch buffer, std::sort them by
// age (compareItemAge) and renumber the ages 1..n in that order. Returns one past
// the highest age (1 when the list is empty, 2 when a single record was found).
s32 CItemBlock::rerankKind(u32 kind) {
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
void CItemBlock::rerankAllKinds() {
    s32 best = 1;
    for (s32 i = 2; i < 14; i++) {
        s32 r = rerankKind(i);
        u16 bb = (u16)best;
        if (bb < (u16)r)
            best = r;
    }
}

// Refresh the party item-slot tables for all 13 characters: for each
// character id, clear the three per-character u16 tables and the six equip
// slots, then for each valid slot resolve the item record, copy its
// (item id, slot, sub-index) entries into the parallel arrays and re-sync
// the slot through the row-table helpers.
void CItemPartySlots::refreshSlots() {
    CItemData* rec;
    u16 t;
    // Rows 1 to 13, so row 13 of each table lies behind its end, as in retail.
    for (s32 id = 1; id <= 13; id++) {
        cf::CtrlObjectParamEntry* cd = cf::CtrlObjectParamWork::getCharEntry((u16)id);
        for (s32 k = 0; k <= 7; k++) {
            mArr1[id][k] = -1;
            mArr2[id][k] = -1;
            mArr3[id][k] = -1;
        }
        s32 n = 0;
        for (s32 s = 0; s <= 5; s++) {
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
                            mArr1[id][n] = (s16)v;
                            mArr2[id][n] = (s16)s;
                            mArr3[id][n] = (s16)k;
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

// Refresh the per-kind impl state (clearSlotGems) of every non-empty record
// in kind's list.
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

// Rebuild the item-box tables: refresh the per-kind impl state for every
// non-empty record of kinds 2,4,5,6,7,8 (clearSlotGems), compact each kind's record
// list into the scratch buffer via CItemBlock::compactKindList (kinds 3 and 9..13 into
// the stack table), then for each character re-sync the six equip slots
// against the compacted indices and the party slot arrays (mArr1/mArr2/
// mArr3), handing each (amount, item id) pair to the kind-impl setSlotGemId.
s32 CItemBlock::rebuildTables() {
    cf::CfGameManager::checkAllItems();
    s16* buf = (s16*)mtl::MemManager::allocate_head(
        mtl::MemManager::getHandleMEM2(), 0x960, 4);
    CItemPartySlots slots;  // 0x290
    s16 out9[0x12c];        // 0x38
    slots.refreshSlots();
    // Refresh the per-kind impl state for the six item categories.
    CItem_clearKindSlotGems(2);
    CItem_clearKindSlotGems(4);
    CItem_clearKindSlotGems(5);
    CItem_clearKindSlotGems(6);
    CItem_clearKindSlotGems(7);
    CItem_clearKindSlotGems(8);
    // Compact each kind's record list into the scratch buffer (the third
    // argument is the out-table capacity; the callee ignores it).
    compactKindList(ITEM_KIND_GEM, buf, 0x12c);
    compactKindList(ITEM_KIND_WEAPON, &buf[0x258 / 2], 0x96);
    compactKindList(ITEM_KIND_HEAD, &buf[0x384 / 2], 0x96);
    compactKindList(ITEM_KIND_BODY, &buf[0x4b0 / 2], 0x96);
    compactKindList(ITEM_KIND_ARM, &buf[0x5dc / 2], 0x96);
    compactKindList(ITEM_KIND_WAIST, &buf[0x708 / 2], 0x96);
    compactKindList(ITEM_KIND_LEGG, &buf[0x834 / 2], 0x96);
    for (s32 k = 9; k < 14; k++) {
        compactKindList(k, out9, 0x12c);
    }
    // Re-sync every character's equip slots against the compacted tables.
    for (s32 id = 1; id <= 13; id++) {
        cf::CtrlObjectParamEntry* cd = cf::CtrlObjectParamWork::getCharEntry((u16)id);
        for (s32 i = 0; i <= 5; i++) {
            s16 slotItem = slots.mSlots[id][i];
            if (slotItem == -1) continue;
            s16 slotVal = -1;
            // A switch changes the code.
            if (i == 0) {
                slotVal = buf[0x384 / 2 + slotItem];
            } else if (i == 1) {
                slotVal = buf[0x4b0 / 2 + slotItem];
            } else if (i == 2) {
                slotVal = buf[0x5dc / 2 + slotItem];
            } else if (i == 3) {
                slotVal = buf[0x708 / 2 + slotItem];
            } else if (i == 4) {
                slotVal = buf[0x834 / 2 + slotItem];
            } else if (i == 5) {
                slotVal = buf[0x258 / 2 + slotItem];
            }
            cd->writeEquipSlot(i, slotVal);
            CItemData* rec = cd->getEquipItem(i);
            for (s32 j = 0; j < 8; j++) {
                if (slots.mArr2[id][j] == i) {
                    s16 slot2 = slots.mArr1[id][j];
                    if (slot2 != -1) {
                        rec->getImpl()->setSlotGemId(
                            rec, slots.mArr3[id][j], buf[slot2]);
                    }
                }
            }
        }
    }
    if (buf != nullptr) mtl::MemManager::deallocate(buf);
    cf::CfGameManager::checkAllItems();
    return 1;
}

// Puts the item into the item block. name-guess. Looks up a record for the family/row in obj: when the BDAT name
// column (string column +0xBD) is in [0x0A, 0x0D] the record is created
// directly via CItemBlock::findOrCreateItem; otherwise a free record is found via
// CItemData_findFreeRec, every family-kind record's rank field is bumped, and the
// record is copied into the slot. *pOut receives the slot index (or -1 when
// no record exists); the created record pointer is returned.
CItemData* CItemData::addToItemBlock(s16* pOut) {
    if (pOut != nullptr) {
        *pOut = -1;
    }
    if (this == nullptr || (mBits >> 20) == 0) {
        return nullptr;
    }
    u32 out2;   // 0x1C
    s32 stride; // 0x18
    BdatValue itemType;        // 0x14
    s32 count;  // 0x10
    s32 stride2;// 0x0C
    s16 out1;   // 0x08
    itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", mBits >> 20);
    bool flag = isStackedKind(itemType.h);
    // Declaring any of these at its first use changes the code.
    s32 i;
    s32 n;
    s32 kind;
    CItemData* r;
    if (flag) {
        r = CItemBlock::findOrCreateItem(mBits >> 20, &out1, mNum, &out2);
        if (pOut != nullptr) *pOut = out1;
    } else {
        r = findFreeRec(&stride, &out1);
        if (r != nullptr) {
            // Bump the rank field of every non-empty family-kind record so
            // the re-ranked families stay in sync with the item block.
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
            if (pOut != nullptr) *pOut = out1;
        }
    }
    return r;
}

// Add an item to a character's kind-3 (sub-slot) table: write -1 to the
// out index, bail when the character id is out of range, locate the 8-byte
// sub-slot record for (charId, sub), and when it is non-empty clear the
// matching gem owner and append the record to the
// item block (addToItemBlock). Finally bumps the kind-impl state via clear.
s32 CItemBlock::clearCharSubSlot(u32 charId, u32 sub, s16* pOut) {
    *pOut = -1;
    if (charId > 0xb) return 0;
    CItemGemOwner* owner = &spItemBlock->mGemOwners[sub + (charId - 1) * 8];
    CItemData* rec = getKindSlot(ITEM_KIND_GEM, charId, sub);
    s32 added = 0;
    if (rec->mBits != 0) {
        owner->mSlot = 0;
        owner->mGem = 0;
        added = (s32)rec->addToItemBlock(nullptr);
    }
    rec->getImpl()->clear(rec);
    return added;
}

// Consume `count` items of family `family` from the item block: each
// iteration resolves the family's kind table via the +0xBD name column,
// finds the matching record, and consumes one record (bumping the kind-impl
// state via clear). When the name column is in [0x0A, 0x0D] the record's +6
// byte caps how many items one record can absorb. Returns the leftover count.
s32 CItemBlock::consumeFamily(u32 family, s32 count) {
    if (family == 0) {
        return count;
    }
    BdatValue itemType;     // 0x14
    itemType = getBdatStringColumnValue(::cf::CfBdat::spItmItemListFileData, "itemType", family);
    bool flag = isStackedKind(itemType.h);
    while (count > 0) {
        CItemData* rec = findItemByFamily(family);
        if (rec == nullptr) break;
        if (flag) {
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

// Build the sort-scratch item-name string: reset the buffer, copy the
// per-family item-name prefix, then resolve the three name parts (family
// name, item name, sub-name) from BDAT columns and concatenate them in a
// console-language-specific order (some languages weave the prefix in
// between the parts). The running lengths are tracked per stage and the
// final length is written to buf->mLen.

char sItemSortNamePrefix[3] = "\xC2\xB6"; // UTF-8 pilcrow

// name-guess, stripped. Evidence: its three texts stand in the string pool between "itemType" and "cylinder_name".
void CItem_lookupNameColumns(BdatHeader* h, u32 row) {
    getBdatStringColumnValue(h, "エーテル鉱石", row);
    getBdatStringColumnValue(h, "name", row);
    getBdatStringColumnValue(h, "qst_name", row);
}

void buildCrystalName(ml::FixStr<64>& out, u32 kind, u32 rank, u32 enemyId, u32 grade, u32 cylinder, u32 skillId) {
    out.clear();
    ml::FixStr<64> rankName;
    ml::FixStr<64> baseName;
    ml::FixStr<64> typeName;
    ml::FixStr<64> sep = sItemSortNamePrefix;
    if (rank - 1 > 5) rank = 1;
    if (grade < 4 || rank >= 11) grade = 4;
    BdatHeader* names = ::cf::CfBdat::spMnuItemFileData;
    rankName = getBdatStringColumnValue(names, "name", rank + 0x94).asStr();
    BdatHeader* enemies = ::cf::CfBdat::spBtlEneListFileData;
    BdatHeader* skills = ::cf::CfBdat::spBtlSkillListFileData;
    BdatHeader* crystals = ::cf::CfBdat::spBtlCrystalNameListFileData;
    if (kind == ITEM_KIND_WEAPON) {
        if (cylinder != 0) {
            baseName = getBdatStringColumnValue(skills, "cylinder_name", skillId).asStr();
        } else {
            BdatValue nameId = getBdatStringColumnValue(enemies, "c_name_id", enemyId);
            baseName = getBdatStringColumnValue(crystals, "name", nameId.b).asStr();
        }
    } else if (kind == ITEM_KIND_GEM) {
        baseName = getBdatStringColumnValue(names, "name", grade + 0x8b).asStr();
    } else {
        baseName = getBdatStringColumnValue(names, "name", grade + 0x8b).asStr();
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

// Initialize an item slot: clamp the kind to [1,6], zero a record sized by
// getItemKindSize(3) when the slot is non-null, then pack the family/kind/
// row ids into the slot word (bits 20-31 / 16-19 / 5-15 / 2-4) and refresh
// the per-category impl state via the vtable method at 0x1C.
void CItemData::initSlot(u32 family, u32 row, u16 kind) {
    kind = kind < 1 ? 1 : (kind > 6 ? 6 : kind);
    CItem_clearRec(this, 3);
    mAttr.mState = 3;
    SetIdent(family, 3, family);
    mWord.mCat = kind;
    mWord.mRow = row;
    mNum = 1;
    getImpl()->setup(this);
}

// Roll one item from the two-column roll list: mutate the two column-name
// strings with the iteration digit, roll against the percent column, and on
// success build a kind-9 scratch record, refresh it via the impl vtable,
// append it to block's record array and copy it out. Returns 1 on success.
s32 CItemFour::rollTwoColPick(u32 row, u32 unused, BdatHeader* bdat, u32 low, u32 enemyId) {
    CItemFour* block = this;
    static char* sIdCol = "crystal1";
    static char* sRateCol = "crystal1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    s32 idx = sLen;
    for (s32 i = 0; i < 2; i++) {
        int ch = 0x31 + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        int pct = getBdatStringColumnValue(bdat, sRateCol, row).b;
        int rnd = ml::math::mtRand(100);
        if (id.h != 0 && rnd < pct) {
            s32 size = getItemKindSize(9);
            if (size != 0) {
                memset(&local, 0, (u32)size);
            }
            local.mAttr.mState = 2;
            local.SetIdent(id.h, 9, id.h);
            local.mNum = 1;
            local.getImpl()->setEnemyId(&local, (u16)enemyId);
            local.getImpl()->setup(&local);
            local.getImpl()->setDropRow(&local, row);
            local.mWord.mLow = low;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

void cf::ItemImpl::setEnemyId(CItemData* item, u16 id) {}

void cf::ItemImpl::setDropRow(CItemData* item, u32 row) {}

// Roll a random item in the kind list (three-column variant): mutate the
// three column-name strings with the iteration digit, read the BDAT name/
// percent columns, and on a successful roll initialise the 52-byte scratch
// record, refresh the kind-impl state (setup/setSlotNum), append it to block's
// record array and copy the record out. Returns 1 on success.
s32 CItemFour::rollThreeCol(u32 row, u32 unused, BdatHeader* bdat, u32 low) {
    CItemFour* block = this;
    static char* sIdCol = "wpn1";
    static char* sRateCol = "wpn1Per";
    static char* sSlotCol = "wpn1_slot";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    s32 idx = sLen;
    for (s32 i = 0; i < 4; i++) {
        int ch = 0x31 + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        sSlotCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b * 100;
        int slotNum = getBdatStringColumnValue(bdat, sSlotCol, row).b;
        int r = ml::math::mtRand(10000);
        if (id.h != 0 && (u32)r < (u32)chance) {
            (&local)->initFromFamily(id.h, 1);
            local.getImpl()->setup(&local);
            local.getImpl()->setSlotNum(&local, (u32)slotNum);
            local.mWord.mLow = low;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Roll a random item in the kind list: mutate the two column-name strings
// with the iteration digit, read the BDAT name columns for the family/row,
// and on a successful roll initialise the 52-byte scratch record, append it
// to block's record array and copy the record out. Returns 1 on success.
s32 CItemFour::rollTwoCol(u32 row, u32 unused, BdatHeader* bdat, u32 low) {
    CItemFour* block = this;
    static char* sIdCol = "uni_wpn1";
    static char* sRateCol = "uni_wpn1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    s32 idx = sLen;
    for (s32 i = 0; i < 8; i++) {
        int ch = 0x31 + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initFromFamily(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mLow = low;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Roll a random item in the kind list (three-column variant): mutate the
// three column-name strings with the iteration digit, read the BDAT name/
// percent columns, and on a successful roll initialise the 52-byte scratch
// record, refresh the kind-impl state (setup/setSlotNum), append it to block's
// record array and copy the record out. Returns 1 on success.
s32 CItemFour::rollThreeColAlt(u32 row, u32 unused, BdatHeader* bdat, u32 low) {
    CItemFour* block = this;
    static char* sIdCol = "equip1";
    static char* sRateCol = "equip1Per";
    static char* sSlotCol = "equip1_slot";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    s32 idx = sLen;
    for (s32 i = 0; i < 4; i++) {
        int ch = 0x31 + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        sSlotCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int slotNum = getBdatStringColumnValue(bdat, sSlotCol, row).b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initFromFamily(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mLow = low;
            local.getImpl()->setSlotNum(&local, (u32)slotNum);
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Same item-roll helper as CItem_rollTwoCol but operating on the
// sIdCol/sRateCol column strings.
s32 CItemFour::rollTwoColAlt(u32 row, u32 unused, BdatHeader* bdat, u32 low) {
    CItemFour* block = this;
    static char* sIdCol = "uni_equip1";
    static char* sRateCol = "uni_equip1Per";
    CItemData local;
    static int sLen = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    s32 idx = sLen;
    for (s32 i = 0; i < 8; i++) {
        int ch = 0x31 + i;
        sIdCol[idx] = ch;
        sRateCol[idx] = ch;
        BdatValue id = getBdatStringColumnValue(bdat, sIdCol, row);
        BdatValue rate = getBdatStringColumnValue(bdat, sRateCol, row);
        int chance = rate.b;
        int r = ml::math::mtRand(100);
        if (id.h != 0 && r < chance) {
            (&local)->initFromFamily(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mLow = low;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Try each of the eight numbered sub-columns for one item roll: mutate the
// two column-name strings' last character with the iteration digit, read the
// BDAT name/percent columns, and on a passing roll build a 52-byte item
// record (CItemData_initFromFamily + setup), tag its low flag bits, append it to block's
// record array, and stop. Returns 1 when a record was appended.
s32 CItemFour::rollSubColumns(u32 item,
                                                  u32 count, BdatHeader* handle, u32 x) {
    CItemFour* block = this;
    static char* sIdCol = "arts1";
    static char* sRateCol = "arts1Per";
    CItemData local;
    s32 len = strlen(sIdCol) - 1;
    memset(&local, 0, 0x34);
    for (s32 i = 0; i < 8; i++) {
        int ch = 0x31 + i;
        sIdCol[len] = ch;
        sRateCol[len] = ch;
        BdatValue id = getBdatStringColumnValue(handle, sIdCol, item);
        int pct = getBdatStringColumnValue(handle, sRateCol, item).b;
        int rnd = ml::math::mtRand(100);
        if (id.h != 0 && rnd < pct) {
            (&local)->initFromFamily(id.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mLow = x;
            block->Append(&local);
            return 1;
        }
    }
    return 0;
}

// Roll up to maxCount items for the shared four-record block: mutate the two
// column-name strings' last character with the iteration digit, read the
// BDAT name/percent columns, and on a passing roll build a 52-byte item
// record (CItemData_initFromFamily + setup) and append it to block's record array.
// forceA/forceB and the second-iteration guarantee force a 100% roll.
void CItemFour::rollForced(u32 row, s32 maxCount,
                              u32 forceA, u32 randomize, u32 forceB) {
    CItemFour* block = this;
    static char* sIdCol = "materia1";
    static char* sRateCol = "materia1Per";
    BdatHeader* handle = ::cf::CfBdat::spCurDropNmlListFileData;
    s32 len = strlen(sIdCol) - 1;
    CItemData local;   // 0x10
    BdatValue r1v;                // 0x0C
    BdatValue r2v;                // 0x08
    s32 added = 0;
    s32 start = 0;
    if (randomize != 0) {
        if (ml::math::mtRand(100) < 25) start = 2;
    }
    for (s32 i = 0; i < 2; i++) {
        int ch = start + (i & 1) + 0x31;
        sIdCol[len] = ch;
        sRateCol[len] = ch;
        r1v = getBdatStringColumnValue(handle, sIdCol, row);
        r2v = getBdatStringColumnValue(handle, sRateCol, row);
        u8 pct = r2v.b;
        int rnd = ml::math::mtRand(100);
        if (forceA != 0 && forceB == 0) pct = 100;
        if (i == 1 && added == 0) pct = 100;
        if (r1v.h != 0 && rnd < pct) {
            (&local)->initFromFamily((u16)r1v.h, 1);
            local.getImpl()->setup(&local);
            local.mWord.mLow = 0;
            block->Append(&local);
            added++;
        }
        if (added >= maxCount) break;
    }
}

// Weighted column pick shared by the four-record rolls: walk the four
// percent weights, taking the first column whose roll passes, for up to 100
// passes; falls back to column 0.
static inline s32 CItemFour_pickWeighted(const u16* probs) {
    for (s32 tries = 0; tries < 100; tries++) {
        for (s32 pick = 0; pick < 4; pick++) {
            if (ml::math::mtRand(100) < probs[pick]) return pick;
        }
    }
    return 0;
}

// Roll up to `count` items into the shared four-record block using the four
// per-item probability columns: read the four u8 percent weights (columns
// +0xF9/+0x103/+0x10B/+0x117), then repeatedly pick a column by weighted
// roll (retrying up to 100 times), roll the matching kind's record
// (CItem_rollThreeColAlt / CItem_rollThreeCol / CItem_rollTwoColPick / CItem_rollSubColumns), and
// dedupe the last two records when they share the same family id.
void CItemFour::rollWeighted4(u32 item, u32 count, u32 row) {
    BdatHeader* handle = ::cf::CfBdat::spCurDropRarListFileData;
    BdatValue equipRate;
    BdatValue weaponRate;
    BdatValue crystalRate;
    BdatValue artsRate;
    u16 probs[4];
    equipRate = getBdatStringColumnValue(handle, "equip_per", item);
    probs[0] = (u16)equipRate.b;
    weaponRate = getBdatStringColumnValue(handle, "wpn_per", item);
    probs[1] = (u16)weaponRate.b;
    crystalRate = getBdatStringColumnValue(handle, "crystal_per", item);
    probs[2] = (u16)crystalRate.b;
    artsRate = getBdatStringColumnValue(handle, "arts_per", item);
    probs[3] = (u16)artsRate.b;
    s32 added = 0;
    while (added < (s32)count) {
        s32 pick = CItemFour_pickWeighted(probs);
        if (pick == 0) {
            added += rollThreeColAlt(item, count, handle, 1);
        } else if (pick == 1) {
            added += rollThreeCol(item, count, handle, 1);
        } else if (pick == 2) {
            added += rollTwoColPick(item, count, handle, 1, row);
        } else if (pick == 3) {
            added += rollSubColumns(item, count, handle, 1);
        }
        // Two picks of the same item family in a row: drop the newer one.
        if ((s32)count > 1 && added > 1) {
            s32 last = getCount() - 1;
            if (last >= 1 && mItems[last].mWord.mId == mItems[last - 1].mWord.mId) {
                added--;
                mCount--;
            }
        }
    }
}

// Roll up to `count` items for the shared four-record block from the four
// per-item probability columns: pick a column by weighted roll (retrying up
// to 100 times), roll the matching kind's record, and dedupe the last two
// records when they share the same family id.
void CItemFour::rollWeighted4B(u32 item, u32 count) {
    BdatHeader* handle = ::cf::CfBdat::spCurDropSprListFileData;
    u16 probs[4];
    BdatValue artsRate;
    BdatValue weaponRate;
    BdatValue uniqueWeaponRate;
    BdatValue uniqueEquipRate;
    artsRate = getBdatStringColumnValue(handle, "arts_per", item);
    probs[0] = (u16)artsRate.b;
    weaponRate = getBdatStringColumnValue(handle, "wpn_per", item);
    probs[1] = (u16)weaponRate.b;
    uniqueWeaponRate = getBdatStringColumnValue(handle, "uni_wpn_per", item);
    probs[2] = (u16)uniqueWeaponRate.b;
    uniqueEquipRate = getBdatStringColumnValue(handle, "uni_equip_per", item);
    probs[3] = (u16)uniqueEquipRate.b;
    s32 added = 0;
    while (added < (s32)count) {
        s32 pick = CItemFour_pickWeighted(probs);
        if (pick == 0) {
            added += rollSubColumns(item, count, handle, 2);
        } else if (pick == 1) {
            added += rollThreeCol(item, count, handle, 2);
        } else if (pick == 2) {
            added += rollTwoCol(item, count, handle, 2);
        } else if (pick == 3) {
            added += rollTwoColAlt(item, count, handle, 2);
        }
        // Two picks of the same item family in a row: drop the newer one.
        if ((s32)count > 1 && added > 1) {
            s32 last = getCount() - 1;
            if (last >= 1 && mItems[last].mWord.mId == mItems[last - 1].mWord.mId) {
                added--;
                mCount--;
            }
        }
    }
}

// Refresh every item in the four-record list: records whose packed kind
// (mWord.mKind) is 9, or whose mAttrBits low bits are 2, get the
// 4-iteration getSlotSkillId refresh; others get the count-driven getSlotGem/getSlotNum refresh.
void CItemFour::refreshFourRec() {
    CItemFour* block = this;
    for (u32 i = 0; i < block->mCount; i++) {
        CItemData* item = &getItem(i);
        if (getItem(i).mWord.mKind == ITEM_KIND_CRYSTAL || CItem_isKindState(getItem(i).mWord.mKind, item, ITEM_KIND_CRYSTAL, 2)) {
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

// Open the item box for an area event: read four BDAT string columns (the
// item ids and a mode byte), reset the shared four-record block, then
// dispatch on the event kind (1: roll up to 2 items; 2: roll 1 + one more;
// 3: roll 1 + one more + a third item).
void CItemFour::openAreaEventBox(s32 kind, u32 row) {
    BdatHeader* handle = ::cf::CfBdat::spCurBtlEneListFileData;
    u32 item1 = ItemColByte(handle, "drop_nml", row);
    u32 item2 = ItemColByte(handle, "drop_rar", row);
    u32 item3 = ItemColByte(handle, "drop_spr", row);
    u32 mode = ItemColByte(handle, "named", row);
    CItemFour* block = &sItemFourBlock;
    block->mCount = 0;
    u32 flag = (mode == 2);
    if (kind == ITEM_KIND_NULL) {
        block->rollForced(item1, 2, 0, 0, 0);
    } else if (kind == ITEM_KIND_WEAPON) {
        block->rollForced(item1, 1, 1, 0, (u16)flag != 0);
        block->rollWeighted4(item2, 2, row);
    } else if (kind == ITEM_KIND_GEM) {
        block->rollForced(item1, 1, 1, 0, (u16)flag != 0);
        block->rollWeighted4(item2, 1, row);
        block->rollWeighted4B(item3, 2);
    }
}

void CItemFour::clearSharedBox() {
    sCItemFourSharedBlock.mCount = 0;
}

// Roll one item-box entry (type 1: fixed pick via CItem_rollForced, type 2:
// weighted dispatch via CItemFour::rollWeighted4, type 3: random via CItemFour::rollWeighted4B)
// into the shared four-record block, gated on three non-zero BDAT columns
// and a free slot. Returns whether the block's record count changed.
s32 CItemFour::rollBoxEntry(s32 type, u32 row) {
    CItemFour* blk = &sCItemFourSharedBlock;
    u32 oldCount = blk->getCount();
    if (oldCount >= 4) return 0;
    BdatHeader* handle = ::cf::CfBdat::spCurBtlEneListFileData;
    u32 a = ItemColByte(handle, "drop_nml", row);
    u32 b = ItemColByte(handle, "drop_rar", row);
    u32 c = ItemColByte(handle, "drop_spr", row);
    if (a == 0 || b == 0 || c == 0) return 0;
    if (type == 1) {
        blk->rollForced(a, 1, 0, 1, 0);
    } else if (type == 2) {
        blk->rollWeighted4(b, 1, row);
    } else if (type == 3) {
        blk->rollWeighted4B(c, 1);
    }
    return blk->mCount > oldCount;
}

// Create the item box contents for the given box id: scan the +0x13A name
// column rows for a match, then for each of the four +0x140 sub-columns
// build a 52-byte item record (CItemData_initFromFamily + setup) and append it to the
// shared four-record block. Refreshes the block and re-syncs it afterwards.
// Returns 1 when any record was created.
s32 CItemFour::createBoxContents(u32 id) {
    char buf[16];           // 0x10
    BdatValue gimmickId;                    // 0x0C
    BdatValue itemId;               // 0x08
    CItemFour* block = &sItemFourBlock;
    block->mCount = 0;
    CItemData scratch;       // 0x20
    memset(&scratch, 0, 0x34);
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
                    (&scratch)->initFromFamily((u16)itemId.h, 1);
                    scratch.getImpl()->setup(&scratch);
                    block->Append(&scratch);
                }
            }
            // Using `block` here changes the code.
            CItemFour* box = &sItemFourBlock;
            box->refreshFourRec();
            CUIWindowManager::createGetItemMulti(box, 0);
            return block->mCount != 0;
        }
    }
    return 0;
}

u32 cf::ItemImpl::getDropRow(CItemData* item) { return 0; }

u8 cf::ItemImpl::getCrystalType(CItemData* item) { return 1; }

u32 cf::ItemImpl::getSlotSkillValue(CItemData* item, u32 idx) { return 0; }

u32 cf::ItemImpl::getSlotSkillRank(CItemData* item, u32 idx) { return 0; }

u8 cf::ItemImpl::getEquipPart(CItemData* item) { return 0; }

void cf::ItemKessyouImpl::setSkillRate(CItemData* item, u32 rate) { item->mGem.mWord.mRate = rate; }

u32 cf::ItemKessyouImpl::getSkillRate(CItemData* item) { return item->mGem.mWord.mRate; }

void cf::ItemKessyouImpl::setSkillValue(CItemData* item, u32 value) { item->mGem.mWord.mValue = value; }

int cf::ItemKessyouImpl::getSkillValue(CItemData* item) {
    return (s16)item->mGem.mWord.mValue;
}

u32 cf::ItemKessyouImpl::getSkillRank(CItemData* item) { return item->mGem.mSlot.mRank; }

u16 cf::ItemKessyouImpl::getSkillId(CItemData* item) { return item->mGem.mSlot.mId; }

CItemRec* cf::ItemKessyouImpl::getSlotGem(CItemData* item, u32 idx) { return &item->mGem; }

u32 cf::ItemKessyouImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

// Zero the record; its size comes from the kind's virtual getSize().
void cf::ItemKessyouImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemKessyouImpl::getSize() { return 16; }

u32 cf::ItemKessyouImpl::getRank(CItemData* item) { return item->mGem.mWord.mRank; }

void cf::ItemPurifyKessyouImpl::setState(CItemData* item, u32 state) { item->mAttr.mState = state; }

u32 cf::ItemPurifyKessyouImpl::getState(CItemData* item) { return item->mAttr.mState; }

void cf::ItemImpl::setState(CItemData* item, u32 state) {}

u32 cf::ItemImpl::getState(CItemData* item) { return 0; }

// Store the gem's skill id and its rank (from getItemRankValue).
void cf::ItemKessyouImpl::setSkillId(CItemData* item, u16 id) {
    item->mGem.mSlot.mId = id;
    item->mGem.mSlot.mRank = getItemRankValue(id);
}

void cf::ItemImpl::setSkillRate(CItemData* item, u32 rate) {}

u32 cf::ItemImpl::getSkillRate(CItemData* item) { return 0; }

int cf::ItemImpl::getSkillValue(CItemData* item) { return 0; }

u32 cf::ItemImpl::getSkillRank(CItemData* item) { return 0; }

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

u32 cf::ItemCrystalImpl::getSlotSkillRank(CItemData* item, u32 idx) {
    return item->mCrystal.mSkills[idx].mRank;
}

u32 cf::ItemCrystalImpl::getSlotSkillId(CItemData* item, u32 idx) {
    return item->mCrystal.mSkills[idx].mId;
}

// Zero the record; its size comes from the kind's virtual getSize().
void cf::ItemCrystalImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemCrystalImpl::getSize() { return 28; }

// Store the skill id of slot index and its rank (from getItemRankValue).
void cf::ItemCrystalImpl::setSlotSkill(CItemData* item, int index, u16 value) {
    CItemSlotFlags* p = &item->mCrystal.mSkills[index];
    p->mId = value;
    p->mRank = getItemRankValue(value);
}

u32 cf::ItemEquipImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

// Clear used item sub-records: for every entry whose index is below the
// live count, reset the matching 8-byte record at 0x08 and, when the slot
// still resolves to a character, refresh its equipment state.
inline void CItemData::clearSlotGems() {
    for (s32 i = 0; i < mCount; i++) {
        if (getSlotGemId(i) != -1 && i < mCount) {
            mEntries[i] = -1;
            memset(mBody + i * 8, 0, 8);
            s32 r = cf::CtrlObjectParamWork::findCharByItem(this);
            if (r > 0) {
                cf::CtrlObjectParamWork::getCharEntry((u16)r)->recollectArtsRows();
            }
        }
    }
}

void cf::ItemEquipImpl::clearSlotGems(CItemData* item) {
    (item)->clearSlotGems();
}

// Set the equipment slot entry at index to value. When replacing a valid
// item (-1 clears the slot instead), refresh the 8-byte sub-record at
// mBody[index*8] from the family-3 impl record; a cleared slot zeroes
// the sub-record. Finally re-sync the character's equipment state.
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
            CtrlObjectParamWork::getCharEntry((u16)c)->recollectArtsRows();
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

// Zero the record; its size comes from the kind's virtual getSize().
void cf::ItemEquipImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemEquipImpl::getSize() { return 52; }

u32 cf::ItemConsImpl::getAddableNum(CItemData* item) { return 99 - item->mNum; }

// Zero the record; its size comes from the kind's virtual getSize().
void cf::ItemConsImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemConsImpl::getSize() { return 8; }

u32 cf::ItemDummyImpl::getAddableNum(CItemData* item) { return 1 - item->mNum; }

// Zero the record; its size comes from the kind's virtual getSize().
void cf::ItemDummyImpl::clear(CItemData* item) {
    memset(item, 0, getSize());
}

u32 cf::ItemDummyImpl::getSize() { return 8; }

CItemFour sItemFourBlock;
CItemFour sCItemFourSharedBlock;
