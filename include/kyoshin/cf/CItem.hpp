#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/cf/CItemBlockApi.hpp"
#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)

#include "kyoshin/cf/CtrlRemoteApi.hpp"

// BDAT row base/count helpers (used by CItemFour::createBoxContents's item-box scan).

#include <stdio.h>  // sprintf

// Global BDAT handles used by CItemRec_packFromBdat's lookups.

// BDAT handle used by CItemFour::rollBoxEntry's item-box creation lookups.

// BDAT handle used by CItemFour::createBoxContents's item-box creation lookups.

// BDAT handle used by CItemFour::rollWeighted4B's random-roll lookups.

// BDAT handles used by buildCrystalName's per-family item-name lookups (a==2
// path picks one of the three by the c argument).

// BDAT handle used by CItem_rollForced's item-roll loop.

// BDAT handles selected by CItem_reCount's category dispatch (cat==2 picks
// ::cf::CfBdat::spItmWpnListFileData, cat in [4,8] picks ::cf::CfBdat::spItmEquipListFileData).
// BDAT handles selected by getItemFamilyBdat's category dispatch (cases 2..7).

// BDAT handle used by CItem_refRow2's slot refresh lookups.

// BDAT handle used by CItemFour::rollWeighted4's weighted random-roll lookups.

// Rebuild the item-box tables / clear the per-slot counts (CItem.cpp).
u16 getItemKindFromFamily(u16 family);
u16 getItemNameIdFromFamily(u16 value);
// Rolls the contents of a treasure box, 0 for nothing.
s32 rollBoxContents(u32 row, u32 flag);

// Per-category name tables indexed by (itemWord >> 7) & 7.
extern const char* sItemNameTableA[7];
extern const char* sItemNameTableB[7];
extern const char* sItemNameTableC[7];

// Column names of the item names.
extern const char* sItemNameColumnA;
extern const char* sItemNameColumnB;

// u8 min/max pair table indexed by CItem_refRow2's slot-size roll.
struct CItemSlotSizeRange {
    u8 min;
    u8 max;
};
extern CItemSlotSizeRange sItemSlotSizeRange[4];

// Item-name prefix string used by buildCrystalName's per-language name
// concatenation (copied to the prefix buffer, then appended in language-
// specific order): a UTF-8 pilcrow.
extern char sItemSortNamePrefix[3];

// Column name; the last character of the string is replaced with '1'.. per loop iteration.
extern char* sItemSingleColumn;

// ---------------------------------------------------------------------------
// Item data types (unit kyoshin/cf/CItem)
// ---------------------------------------------------------------------------

// Kind of an item: column "itemType" of ITM_itemlist, which picks the table that describes it (getItemFamilyBdat).
// The names are guesses after those tables.
enum ItemKind {
    ITEM_KIND_NONE = 0,
    ITEM_KIND_NULL = 1, // CfBdat::spItmNullListFileData
    ITEM_KIND_WEAPON = 2, // ITM_wpnlist
    ITEM_KIND_GEM = 3, // BTL_skilllist, class ItemKessyouImpl: the gems of the equipment
    ITEM_KIND_HEAD = 4, // ITM_equiplist, as the next four
    ITEM_KIND_BODY = 5,
    ITEM_KIND_ARM = 6,
    ITEM_KIND_WAIST = 7,
    ITEM_KIND_LEGG = 8,
    ITEM_KIND_CRYSTAL = 9, // ITM_crystallist, class ItemCrystalImpl: what gems are made of
    ITEM_KIND_COLLECT = 10, // ITM_collectlist
    ITEM_KIND_MATERIAL = 11, // ITM_materiallist
    ITEM_KIND_VALUABLE = 12, // ITM_valuablelist
    ITEM_KIND_ARTS = 13 // ITM_artslist
};

// Column "arm_type" of ITM_equiplist. Medium and heavy armour need a skill. The higher types are the units of
// Fiora's leg slot, each with its own talent art. name-guess
enum ArmType {
    ARM_TYPE_LIGHT = 1,
    ARM_TYPE_MEDIUM = 2,
    ARM_TYPE_HEAVY = 3
};

// Orders of the sort menus of the item screens (CItemBlock::getSortType), a set for each kind of item; the equal ones
// keep the order they had. name-guess: the names follow what CItemBoxGridFull::ResortGridEntries does.
enum ItemSort {
    ITEM_SORT_AGE = 0 // CItemData::mAge; the first entry of every menu
};

// name-guess
enum WeaponSort {
    WEAPON_SORT_DAMAGE = 1, // highest first, as in the other orders by a number
    WEAPON_SORT_CRITICAL_RATE = 2,
    WEAPON_SORT_GUARD_RATE = 3,
    WEAPON_SORT_GEMS_LAST = 4, // weapons with set gems
    WEAPON_SORT_GEMS_FIRST = 5,
    WEAPON_SORT_PRICE = 6
};

// name-guess
enum ArmourSort {
    ARMOUR_SORT_PHYSICAL_DEFENCE = 1,
    ARMOUR_SORT_ETHER_DEFENCE = 2,
    ARMOUR_SORT_LIGHT_FIRST = 3,
    ARMOUR_SORT_MEDIUM_FIRST = 4,
    ARMOUR_SORT_HEAVY_FIRST = 5,
    ARMOUR_SORT_EVASION = 6, // lowest evasion rate first
    ARMOUR_SORT_GEMS_LAST = 7,
    ARMOUR_SORT_GEMS_FIRST = 8,
    ARMOUR_SORT_PRICE = 9
};

// name-guess
enum GemSort {
    GEM_SORT_RANK = 1,
    GEM_SORT_WEAPON_FIRST = 2, // gems for weapons, then for both
    GEM_SORT_ARMOUR_FIRST = 3, // gems for armour, then for both
    GEM_SORT_BOTH_FIRST = 4, // gems for both, then for weapons
    GEM_SORT_SKILL_1 = 5, // the skill category 1, and so on
    GEM_SORT_SKILL_2 = 6,
    GEM_SORT_SKILL_3 = 7,
    GEM_SORT_SKILL_4 = 8,
    GEM_SORT_SKILL_5 = 9,
    GEM_SORT_SKILL_6 = 10,
    GEM_SORT_PRICE = 11
};

// name-guess
enum CrystalSort {
    CRYSTAL_SORT_RANK = 1,
    CRYSTAL_SORT_SKILL = 2,
    CRYSTAL_SORT_PRICE = 3
};

// name-guess
enum CollectSort {
    COLLECT_SORT_TYPE = 1,
    COLLECT_SORT_NUMBER = 2,
    COLLECT_SORT_NEEDED = 3, // for a vision, then for a quest
    COLLECT_SORT_PRICE = 4
};

// name-guess
enum MaterialSort {
    MATERIAL_SORT_NUMBER = 1,
    MATERIAL_SORT_NEEDED = 2, // for a vision, then for a quest
    MATERIAL_SORT_PRICE = 3
};

// name-guess
enum ArtsSort {
    ARTS_SORT_LEARNABLE_LAST = 1,
    ARTS_SORT_LEARNABLE_FIRST = 2,
    ARTS_SORT_PRICE = 3
};

// name-guess: column "attach" of BTL_skilllist, the equipment a gem can be set in.
enum SkillFit {
    SKILL_FITS_ALL = 0,
    SKILL_FITS_WEAPON = 1,
    SKILL_FITS_ARMOUR = 2
};

// Packed item word at +0x00 of every item record. The item id is the top 12 bits.
struct CItemWord {
    /* bits  0-11 */ u32 mId : 12;    // item family id (ITM itemList row)
    /* bits 12-15 */ u32 mKind : 4;   // ItemKind (getItemKindSize key)
    /* bits 16-26 */ u32 mRow : 11;   // per-category BDAT row
    /* bits 27-29 */ u32 mCat : 3;    // rank / sub-category
    /* bits 30-31 */ u32 mLow : 2;
};

// Byte +0x07 of an item record: 6-bit attribute type over 2 state bits.
struct CItemAttr {
    u8 mAtr : 6;
    u8 mState : 2;
};

// 16-bit slot entry (gem/skill slots, CItemRec +4): 12-bit id, 3-bit rank, flag.
struct CItemSlotFlags {
    u16 mId : 12;
    u16 mRank : 3;
    u16 mEnabled : 1;
};

// Packed word of an 8-byte CItemRec: 11/11/3/7 bit fields.
struct CItemRecWord {
    u32 mId : 11;
    u32 mValue : 11;
    u32 mRank : 3;
    u32 mRate : 7;
};

// 8-byte item record written by CItemRec_packFromBdat (u32 packed word + u16 flags).
struct CItemRec {
    /* 0x00 */ union {
        u32 mBits;
        CItemRecWord mWord;
    };
    /* 0x04 */ union {
        u16 mSlotBits;
        CItemSlotFlags mSlot;
    };

    bool isEnabled() const { return mSlot.mEnabled; }
    void packFromBdat(u32 itemId, u16 skillId, u32 enabled, u32 rank);
};

// ---------------------------------------------------------------------------
// Item data types (unit kyoshin/cf/CItem)
// ---------------------------------------------------------------------------

// Item record: 32-bit packed word at 0x00, record buffer at 0x08.
// CItemData_setCatAndPack / CItemData_setRowAndPack pack bitfields into field_00; CItemRec_packFromBdat
// fills the 8-byte record at field_08.
struct CItemCylinder {
    u16 mIsCylinder : 1;
    u16 mEnemyId : 15;
};

// Crystal record body (+0x08..0x17, kind 9): four skill slots (id + rank),
// the drop-list row, the four per-slot skill values and the "crs_type" byte.
struct CItemCrystalBody {
    /* 0x08 */ CItemSlotFlags mSkills[4];
    /* 0x10 */ u16 mDropRow;
    /* 0x12 */ u8 mSkillValues[4];
    /* 0x16 */ u8 mCrystalType;
    /* 0x17 */ u8 pad_17;
};

// Record stride for an item category (CItem.cpp).
int getItemKindSize(u32 kind);

namespace cf {
class ItemImpl;
}

// Item record (52 bytes): packed item word at 0x00, flags at 0x04-0x07, the
// category body at 0x08, gem-slot entries at 0x28 with their count at 0x30.
// Inventory tables store each record at its category size (getItemKindSize).
struct CItemData {
    // Default ctor zeroes the flag halfword (+4) then the packed word (+0).
    CItemData() {
        mAge = 0;
        mBits = 0;
    }
    // Copies only the category-sized prefix of the source record.
    CItemData(const CItemData& other) { copyRecordByCat(&other); }
    // Copies only the category-sized prefix of the source record (CItem.cpp).
    CItemData& operator=(const CItemData& other);
    // Category-sized record copy (CItem.cpp); backs the copy constructor.
    CItemData* copyRecordByCat(const CItemData* src);

    // Packs the item id, category and per-category row into the item word.
    void SetIdent(u32 id, u32 kind, u32 row) {
        mWord.mId = id;
        mWord.mKind = kind;
        mWord.mRow = row;
    }
    // name-guess. Item id and category of the item word.
    u16 getId() { return mWord.mId; }
    u16 getKind() { return mWord.mKind; }
    u8 getSlotNum() const { return mCount; }
    // Rank/sub-category bits of the item word.
    u32 getItemCat() const { return mWord.mCat; }
    s16 getSlotGemId(s32 idx) const { s16 v = 0; if (idx < getSlotNum()) v = mEntries[idx]; return v; }
    void clearSlotGems();
    CItemData* slotRec(s32 idx);
    // Recount the gem slots from the family's "jwl_slot" column.
    void reCount();

    // Rank through the item's impl (defined after CItemData::getImpl).
    u16 getRank();
    // Skill id/value through the item's impl (same shape as getRank).
    u16 getSkillId();
    int getSkillValue();
    // Gem slots through the item's impl.
    u16 getGemSlotNum() const;
    const CItemRec* getGemSlot(u32 idx) const;
    u32 getGemSlotId(int idx) const;

    // name-guess. Const read: CItemBoxGrid::ShowCellBadge tests the kind that IsKind9State1 has loaded.
    bool isKind9() const { return mWord.mKind == ITEM_KIND_CRYSTAL; }

    // Kind-9 items in state 2 (CMCCrystalInfo::ShowItem tests it next to state 3).
    bool IsKind9State1() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == 1) r = true;
        return r;
    }

    bool IsKind9State2() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == 2) r = true;
        return r;
    }

    // Kind-9 items whose low state bits are both set (names show MNU_item
    // row 0x9C instead of their own).
    bool IsKind9State3() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == 3) r = true;
        return r;
    }

    CItemData* findFreeRec(s32* pStride, s16* pOut);

    // Record helpers (CItem.cpp).
    u32 lookupBdatCol(const char* colName);
    // Set the rank through the item's CItemImpl.
    void setRank(u32 rank);
    // (Re)initialize from a family id with a stack count.
    void initFromFamily(u32 family, u32 count);
    void initKind9Rec(u16 id);
    void enableFamFlag(u32 family);
    CItemData* addToItemBlock(s16* pOut);
    void initSlot(u32 family, u32 row, u16 kind);

    // Lazy item-impl accessor: returns the per-category impl instance for rec.
    cf::ItemImpl* getImpl() const;

    /* 0x00 */ union {
        u32 mBits;
        CItemWord mWord;
    };
    /* 0x04 */ union {
        u16 mAge;  // kept across CItemData_initFromFamily's record clear
        struct {
            u8 pad_04;
            u8 pad_05;
        };
    };
    /* 0x06 */ u8 mNum;
    /* 0x07 */ union {
        u8 mAttrBits;
        CItemAttr mAttr;
    };
    // Category body: records are stored at the category's size (getItemKindSize),
    // so only the body of the record's kind is valid.
    /* 0x08 */ union {
        u8 mBody[0x20];
        CItemRec mGem;              // kessyou (kind 3): the gem's skill record
        CItemCrystalBody mCrystal;  // crystal (kind 9)
        CItemRec mGems[4];          // equip: the gem record socketed in each slot
        struct {
            u8 pad_08[0x10];
            /* 0x18 */ union {
                u16 pad_18;
                CItemCylinder mCylinder;
            };
            /* 0x1A */ u16 pad_1A;
        };
    };
    /* 0x28 */ s16 mEntries[4];
    /* 0x30 */ u8 mCount;
    /* 0x31 */ u8 mEquipPart;
    /* 0x32 */ u8 pad_32;
    /* 0x33 */ u8 pad_33;
};

// Four 52-byte item records followed by a u32 count (stride 0x34; count at
// 0xD0). CItem_refreshFourRec refreshes each record in place.
struct CItemFour {
    /* 0x00 */ CItemData mItems[4];
    /* 0xD0 */ u32 mCount;
    CItemFour() : mCount(0) {}

    CItemData& getItem(int i) { return mItems[i]; }
    // name-guess: const read; retail reloads the count before decrementing it.
    u32 getCount() const { return mCount; }

    // Appends a copy of the category-sized prefix of rec.
    void Append(const CItemData* rec) {
        CItemData* dst = &mItems[mCount++];
        memcpy(dst, rec, (u32)getItemKindSize(rec->mWord.mKind));
    }

    s32 rollTwoColPick(u32 row, u32 unused, BdatHeader* bdat, u32 low, u32 enemyId);
    s32 rollThreeCol(u32 row, u32 unused, BdatHeader* bdat, u32 low);
    s32 rollThreeColAlt(u32 row, u32 unused, BdatHeader* bdat, u32 low);
    s32 rollTwoCol(u32 row, u32 unused, BdatHeader* bdat, u32 low);
    s32 rollTwoColAlt(u32 row, u32 unused, BdatHeader* bdat, u32 low);
    s32 rollSubColumns(u32 item, u32 count, BdatHeader* handle, u32 x);
    void rollForced(u32 row, s32 maxCount, u32 forceA, u32 randomize, u32 forceB);
    void rollWeighted4(u32 item, u32 count, u32 row);
    void rollWeighted4B(u32 item, u32 count);
    void refreshFourRec();

    static void openAreaEventBox(s32 kind, u32 row);
    static void clearSharedBox();
    static s32 rollBoxEntry(s32 type, u32 row);
    static s32 createBoxContents(u32 id);
};

// Shared four-record item block used by CItemFour::openAreaEventBox / CItemFour::createBoxContents.
extern CItemFour sItemFourBlock;
extern CItemFour sCItemFourSharedBlock;

// Scratch buffer allocated by CItemBlock::rerankKind (0x644 bytes): up to 0x190
// collected record pointers, then the count word at 0x640.
struct CItemAgeSortBuf {
    /* 0x000 */ CItemData* mRecs[0x190];
    /* 0x640 */ s32 mCount;
};

// Comparator used by CItemBlock::rerankKind's sort: 1 when a's age (the u16 at
// record+4) is lower than b's.
int compareItemAge(CItemData* const& a, CItemData* const& b);

// Global item inventory (spItemBlock; 0x12120 bytes from MEM2, saved
// verbatim by CfNandManager). Records are stored at their category size
// (getItemKindSize): the six equipment kinds hold full 0x34-byte CItemData
// records, the other kinds pack shorter record prefixes. Each equipment table
// holds 0xA3 records; CItemBlock::getKindSlot addresses entry idx + 0x96 for
// party member idx (1..11). CItemBlock::getKindList hands the per-kind tables
// out as raw byte ranges with their stride.
struct CItemBlock {

    static void create();
    static void destroy();
    // The party's money (item block +0x120E8), clamped to 999999999.
    static void setMoney(u32 value);
    static void addMoney(u32 value);
    static u32 getMoney();
    static void setFamilyFlag(u32 v, u32 set);
    static u32 setKindFlag(u32 v, u32 set, u32 kind);
    static u32 testKindFlag(u32 v, u32 kind);
    // Item-slot randomizer: counts non-empty slots for a kind.
    static s32 getSlotCount(u32 kind);
    static unsigned short getSortType(int index);
    static void setSortType(int index, short value);
    static CItemData* getKindSlot(s32 kind, u32 idx, u32 sub);
    static CItemGemOwner* getGemOwner(u32 pcId, u32 slot);
    static void addSlotCount(u32 x);
    static void clearSlotCount();
    static u8* getKindList(u32 kind, s32* outCount, s32* outStride);
    static u32 countKindSlots(u16 kind);
    // Item record lookup by kind + entry id.
    static CItemData* getKindItem(u32 kind, s16 index);
    // Count the zero records in a kind's list (minus the randomizer result for
    // categories 2..8).
    static s32 countEmpty(u32 kind);
    // Find a free record in the item-block list for arg (writes the record
    // index to *pOut).
    static CItemData* findFreeItem(u32 kind, s16* pOut, u32 family);
    static u32 getFamilyCount(u16 family);
    static CItemData* findOrCreateItem(u16 family, s16* pOutIndex, u32 num, u32* pOutAdded);
    static CItemData* addItem(u16 family, u32 num);
    // Locate the record whose family id matches (null when none).
    static CItemData* findItemByFamily(u32 family);
    // Compact one kind's record list into the out table
    // (the capacity argument is ignored by the callee).
    static int compactKindList(u32 kind, s16* out, s32 capacity);
    static s32 rerankKind(u32 kind);
    static void rerankAllKinds();
    static s32 rebuildTables();
    static s32 clearCharSubSlot(u32 charId, u32 sub, s16* pOut);
    static s32 consumeFamily(u32 family, s32 count);
    /* 0x00000 */ CItemData mKind4[0xA3];
    /* 0x0211C */ CItemData mKind5[0xA3];
    /* 0x04238 */ CItemData mKind6[0xA3];
    /* 0x06354 */ CItemData mKind7[0xA3];
    /* 0x08470 */ CItemData mKind8[0xA3];
    /* 0x0A58C */ CItemData mKind2[0xA3];
    /* 0x0C6A8 */ u8 mKind9[300 * 0x1C];
    /* 0x0E778 */ u8 mKind3[300 * 0x10];
    /* 0x0FA38 */ u8 mKind13[240 * 8];
    /* 0x101B8 */ u8 mKind10[300 * 8];
    /* 0x10B18 */ u8 mKind11[300 * 8];
    /* 0x11478 */ u8 mKind12[200 * 8];
    // Kind-3 records socketed per party member (8 sub-slots of 0x10 bytes).
    /* 0x11AB8 */ u8 mCharKind3[11 * 8][0x10];
    // Owner of each socketed kind-3 record above.
    /* 0x12038 */ CItemGemOwner mGemOwners[11 * 8];
    /* 0x120E8 */ u32 mMoney;
    /* 0x120EC */ u16 mSortTypes[0x0E];
    /* 0x12108 */ u32 mFamilyFlags;
    /* 0x1210C */ u32 mKind2Members;
    /* 0x12110 */ u32 mSlotCount;
    /* 0x12114 */ u16 mKind4Members;
    /* 0x12116 */ u16 mKind5Members;
    /* 0x12118 */ u16 mKind6Members;
    /* 0x1211A */ u16 mKind7Members;
    /* 0x1211C */ u16 mKind8Members;
};

// Global item block (allocated once; freed by CItemBlock::destroy).
extern CItemBlock* spItemBlock;

// u16 flag table compared against the item kind by CItemBlock::setFamilyFlag.
extern u16 sItemFamFlagTable[];

// Build a crystal's display name from its rank, cylinder, enemy and skill names.
void buildCrystalName(ml::FixStr<64>& out, u32 kind, u32 rank, u32 enemyId, u32 grade, u32 cylinder, u32 skillId);

// Item-implementation classes returned by CItemData::getImpl.
#include "kyoshin/cf/CItemImpl.hpp"

inline u16 CItemData::getRank() {
    return getImpl()->getRank(this);
}

inline u16 CItemData::getGemSlotNum() const {
    return getImpl()->getSlotNum(this);
}

inline const CItemRec* CItemData::getGemSlot(u32 idx) const {
    // The cast stays: getSlotGem hands out a record to write to, so it cannot take a const one.
    return getImpl()->getSlotGem(const_cast<CItemData*>(this), idx);
}

inline u32 CItemData::getGemSlotId(int idx) const {
    return getImpl()->getSlotGemId(this, idx);
}

inline u16 CItemData::getSkillId() {
    return getImpl()->getSkillId(this);
}

inline int CItemData::getSkillValue() {
    return getImpl()->getSkillValue(this);
}

// Console language id (0..6): CDeviceSC::getLanguage from
// monolib/device/CDeviceSC.hpp.

// ---------------------------------------------------------------------------
// Party item-slot bookkeeping table (CItemParty_refreshSlots)
// ---------------------------------------------------------------------------

// Per-party inventory/equip-slot tables refreshed by CItemParty_refreshSlots: the 13
// characters (ids 1..13) each own six equip slots and up to eight parallel
// (item id, slot, sub-index) tuples. Every array is indexed by the id itself,
// so row 0 is unused and row 13 runs one row past the end, as in retail (its
// CItemBlock::rebuildTables has room for 0x30C bytes and no more). -1 is an
// empty entry.
struct CItemPartySlots {
    /* 0x000 */ s16 mSlots[13][6];
    /* 0x09C */ s16 mArr1[13][8];
    /* 0x16C */ s16 mArr2[13][8];
    /* 0x23C */ s16 mArr3[13][8];

    void refreshSlots();
};

// Character-data / equip-table helpers (defined in CtrlObjectParam.cpp):
// resolve the item instance for an equip slot, set an equip-slot entry, and
// the u16 row-table readers/writers used by the party item-slot refresh.
namespace cf { struct CtrlObjectParamEquipStats; }

// Item record / slot helpers (CItem.cpp).
void CItem_lookupItemIdColumns(BdatHeader* h, u32 row);
void CItem_lookupNameColumns(BdatHeader* h, u32 row);
