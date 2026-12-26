#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)

#include <stdio.h>  // sprintf

// Where a held gem belongs: the equipment slot counted from 1 (0 = there is no gem) and the gem slot in it.
struct CItemGemOwner {
    /* 0x0 */ s8 mSlot;
    /* 0x1 */ s8 mGem;
};

// The table that describes an item, with its kind and its row there.
BdatHeader* getItemKindBdat(u32 itemId, u16* outKind, u16* outRow);

// Kind (ItemKind) of an item, and its row in the table of the kind, by its id in ITM_itemlist.
u16 getItemKind(u16 itemId);
u16 getItemRow(u16 itemId);
// Draws which box (ItemDrop) an enemy leaves behind. `row` is that of the enemy.
s32 rollEnemyDrop(u32 row, u32 isParty);

// Columns of BTL_skilllist for each rank: the lowest and the highest value of a skill, and its chance.
extern const char* sSkillLowerColumns[7];
extern const char* sSkillUpperColumns[7];
extern const char* sSkillPercentColumns[7];

// Columns of the name of an item and of the one used for quests.
extern const char* sNameColumn;
extern const char* sQuestNameColumn;

// Values that the skills of a new crystal can have.
struct CItemSkillValueRange {
    u8 min;
    u8 max;
};
extern CItemSkillValueRange sSkillValueRanges[4];

extern char sCrystalNameSpace[3];

// Column of a gem of the equipment lists; the last character is overwritten with the number.
extern char* sGemColumn;

// ---------------------------------------------------------------------------
// Item data types (unit kyoshin/cf/CItem)
// ---------------------------------------------------------------------------

// Kind of an item: column "itemType" of ITM_itemlist, which picks the table that describes it (getItemKindBdat).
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
// keep the order they had. name-guess: the names follow what CItemBoxGridFull::Sort does.
enum ItemSort {
    ITEM_SORT_AGE = 0 // CItemData::mAge; the first entry of every menu
};

// name-guess
enum WeaponSort {
    WEAPON_SORT_DAMAGE = 1, // highest first, as in the other orders by a number
    WEAPON_SORT_CRITICAL_RATE = 2,
    WEAPON_SORT_GUARD_RATE = 3,
    WEAPON_SORT_FIXED_GEM_LAST = 4, // weapons with a gem of their own
    WEAPON_SORT_FIXED_GEM_FIRST = 5,
    WEAPON_SORT_PRICE = 6
};

// name-guess
enum ArmourSort {
    ARMOUR_SORT_PHYSICAL_DEFENCE = 1,
    ARMOUR_SORT_ETHER_DEFENCE = 2,
    ARMOUR_SORT_LIGHT_FIRST = 3,
    ARMOUR_SORT_MEDIUM_FIRST = 4,
    ARMOUR_SORT_HEAVY_FIRST = 5,
    ARMOUR_SORT_WEIGHT = 6, // lightest first
    ARMOUR_SORT_FIXED_GEM_LAST = 7,
    ARMOUR_SORT_FIXED_GEM_FIRST = 8,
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
    COLLECT_SORT_NEEDED = 3, // for a quest, then for a vision
    COLLECT_SORT_PRICE = 4
};

// name-guess
enum MaterialSort {
    MATERIAL_SORT_NUMBER = 1,
    MATERIAL_SORT_NEEDED = 2, // for a quest, then for a vision
    MATERIAL_SORT_PRICE = 3
};

// name-guess
enum ArtsSort {
    ARTS_SORT_LEARNABLE_FIRST = 1,
    ARTS_SORT_LEARNABLE_LAST = 2,
    ARTS_SORT_PRICE = 3
};

// name-guess: column "attach" of BTL_skilllist, the equipment a gem can be set in.
enum SkillFit {
    SKILL_FITS_ALL = 0,
    SKILL_FITS_WEAPON = 1,
    SKILL_FITS_ARMOUR = 2
};

// name-guess: what a beaten enemy leaves, column "drop_nml", "drop_rar" or "drop_spr" of the enemy list. It is also the
// kind of the treasure box.
enum ItemDrop {
    ITEM_DROP_NONE = 0,
    ITEM_DROP_NORMAL = 1,
    ITEM_DROP_RARE = 2,
    ITEM_DROP_SUPER_RARE = 3
};

// First word of every item.
struct CItemWord {
    /* bits  0-11 */ u32 mId : 12;    // row of ITM_itemlist
    /* bits 12-15 */ u32 mKind : 4;   // ItemKind
    /* bits 16-26 */ u32 mRow : 11;   // row of the table of the kind
    /* bits 27-29 */ u32 mRank : 3;   // 1 to 6 for E to S
    /* bits 30-31 */ u32 mRarity : 2; // drop list it comes from: 0 normal, 1 rare, 2 super rare; nothing reads it
};

// name-guess: where an item comes from (CItemAttr::mState).
enum ItemState {
    ITEM_STATE_LIST = 1, // ITM_itemlist
    ITEM_STATE_DROP = 2, // a crystal of the drop list
    ITEM_STATE_MADE = 3 // put together from a skill and a rank, as in gem crafting
};

struct CItemAttr {
    u8 mAtr : 6; // cf::Element of a crystal
    u8 mState : 2; // ItemState
};

// A skill of a gem or a crystal.
struct CItemSlotFlags {
    u16 mId : 12;    // row of BTL_skilllist
    u16 mGroup : 3;  // getSkillIdGroup
    u16 mEnabled : 1;
};

struct CItemRecWord {
    u32 mId : 11;    // row of ITM_itemlist
    u32 mValue : 11; // strength of the skill, percent
    u32 mRank : 3;
    u32 mRate : 7;   // chance of the skill, percent
};

// A gem in a record: packed word and slot (packFromBdat).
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

// A cylinder instead of a crystal, and the enemy the crystal comes from.
struct CItemCylinder {
    u16 mIsCylinder : 1;
    u16 mEnemyId : 15;
};

// What a crystal has besides the common part: up to four skills and their values.
struct CItemCrystalBody {
    /* 0x08 */ CItemSlotFlags mSkills[4];
    /* 0x10 */ u16 mDropRow;
    /* 0x12 */ u8 mSkillValues[4];
    /* 0x16 */ u8 mCrystalType;
    /* 0x17 */ u8 pad_17;
};

// Bytes of a record of the kind.
int getItemKindSize(u32 kind);

namespace cf {
class ItemImpl;
}

// An item. The item block keeps only as many bytes of it as its kind needs (getItemKindSize): the whole only for weapons
// and armour, whose gem slots stand at the end.
struct CItemData {
    CItemData() {
        mAge = 0;
        mBits = 0;
    }
    CItemData(const CItemData& other) { copyRecord(&other); }
    // Both copy only what the kind needs.
    CItemData& operator=(const CItemData& other);
    CItemData* copyRecord(const CItemData* src);

    void SetIdent(u32 id, u32 kind, u32 row) {
        mWord.mId = id;
        mWord.mKind = kind;
        mWord.mRow = row;
    }
    // name-guess
    u16 getId() { return mWord.mId; }
    u16 getKind() { return mWord.mKind; }
    u8 getSlotNum() const { return mCount; }
    // The rank as it stands in the item; getRank asks the kind.
    u32 getRankBits() const { return mWord.mRank; }
    s16 getSlotGemId(s32 idx) const { s16 v = 0; if (idx < getSlotNum()) v = mEntries[idx]; return v; }
    void clearSlotGems();
    CItemData* slotRec(s32 idx);
    // Reads the number of gem slots anew.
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

    // name-guess, as the names of the three below. Const read: CItemBoxGrid::SetCellIcon tests the kind that
    // isListCrystal has loaded.
    bool isCrystal() const { return mWord.mKind == ITEM_KIND_CRYSTAL; }

    // A crystal of the item list.
    bool isListCrystal() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == ITEM_STATE_LIST) r = true;
        return r;
    }

    // A crystal dropped by an enemy, or a cylinder.
    bool isDropCrystal() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == ITEM_STATE_DROP) r = true;
        return r;
    }

    // A crystal the player made; all of them show the same name (MNU_item row 0x9C).
    bool isMadeCrystal() const {
        bool r = false;
        if (mWord.mKind == ITEM_KIND_CRYSTAL && mAttr.mState == ITEM_STATE_MADE) r = true;
        return r;
    }

    CItemData* findFreeRec(s32* pStride, s16* pOut);

    u32 lookupBdatCol(const char* colName);
    void setRank(u32 rank);
    // Make this another item. setup of the kind fills in the rest.
    void initItem(u32 itemId, u32 num);
    void initMadeCrystal(u16 id);
    void initListCrystal(u32 itemId);
    CItemData* addToItemBlock(s16* pOut);
    void initGem(u32 itemId, u32 skillId, u16 rank);

    // The functions of its kind.
    cf::ItemImpl* getImpl() const;

    /* 0x00 */ union {
        u32 mBits;
        CItemWord mWord;
    };
    /* 0x04 */ union {
        u16 mAge;  // 0 for the newest item, counts up with every one that is added; the lists can be sorted by it
        struct {
            u8 pad_04;
            u8 pad_05;
        };
    };
    /* 0x06 */ u8 mNum; // how many of it, 99 at most
    /* 0x07 */ union {
        u8 mAttrBits;
        CItemAttr mAttr;
    };
    // Depends on the kind.
    /* 0x08 */ union {
        u8 mBody[0x20];
        CItemRec mGem;              // gem: its skill record
        CItemCrystalBody mCrystal;  // crystal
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
    /* 0x28 */ s16 mEntries[4]; // places of the set gems in the item block, -1 for an empty slot
    /* 0x30 */ u8 mCount; // gem slots
    /* 0x31 */ u8 mEquipPart; // 1 to 5 armour from head to legs, 6 weapon
    /* 0x32 */ u8 pad_32;
    /* 0x33 */ u8 pad_33;
};

// Up to four items: the contents of a treasure box, or what was stolen in a battle. name-guess: the functions.
struct CItemFour {
    /* 0x00 */ CItemData mItems[4];
    /* 0xD0 */ u32 mCount;
    CItemFour() : mCount(0) {}

    CItemData& getItem(int i) { return mItems[i]; }
    // name-guess: const read; retail reloads the count before decrementing it.
    u32 getCount() const { return mCount; }

    void Append(const CItemData* rec) {
        CItemData* dst = &mItems[mCount++];
        memcpy(dst, rec, (u32)getItemKindSize(rec->mWord.mKind));
    }

    s32 rollCrystal(u32 row, u32 unused, BdatHeader* bdat, u32 rarity, u32 enemyId);
    s32 rollWeapon(u32 row, u32 unused, BdatHeader* bdat, u32 rarity);
    s32 rollEquip(u32 row, u32 unused, BdatHeader* bdat, u32 rarity);
    s32 rollUniqueWeapon(u32 row, u32 unused, BdatHeader* bdat, u32 rarity);
    s32 rollUniqueEquip(u32 row, u32 unused, BdatHeader* bdat, u32 rarity);
    s32 rollArts(u32 row, u32 unused, BdatHeader* bdat, u32 rarity);
    void rollNormalList(u32 row, s32 maxCount, u32 isCertain, u32 isSteal, u32 isNamed);
    void rollRareList(u32 row, u32 count, u32 enemyId);
    void rollSuperRareList(u32 row, u32 count);
    void readSlots();

    static void rollEnemyBox(s32 drop, u32 enemyRow);
    static void clearStolenItems();
    static s32 stealItem(s32 drop, u32 enemyRow);
    static s32 openGimmickBox(u32 id);
};

// Contents of the treasure box being opened.
extern CItemFour sBoxItems;
// What was stolen (BATTLE_STATUS_STEAL); the party gets it at the end of the battle.
extern CItemFour sStolenItems;

// The items that CItemBlock::renumberAges sorts.
struct CItemAgeSortBuf {
    /* 0x000 */ CItemData* mRecs[400];
    /* 0x640 */ s32 mCount;
};

int compareItemAge(CItemData* const& a, CItemData* const& b);

// The items and the money of the party; CfNandManager saves it as it is. A kind has its list of records, each as long as
// the kind needs (getItemKindSize). Of the 163 records for a kind of equipment 150 are for the party. The one at 150 + n
// holds the equipment of the character n (1 to 11) while that one is away, "hold box" in the scripts; its gems are in
// mHeldGems.
struct CItemBlock {

    static void create();
    static void destroy();
    // The money, 999999999 at most.
    static void setMoney(u32 value);
    static void addMoney(u32 value);
    static u32 getMoney();
    static void setCharPlaces(u32 charId, u32 set);
    static u32 setHeldFlag(u32 charId, u32 set, u32 kind);
    static u32 testHeldFlag(u32 charId, u32 kind);
    static s32 countHeld(u32 kind);
    static unsigned short getSortType(int index);
    static void setSortType(int index, short value);
    static CItemData* getHeldItem(s32 kind, u32 charId, u32 gem);
    static CItemGemOwner* getGemOwner(u32 charId, u32 gem);
    static void addItemLimit(u32 num);
    static void clearItemLimit();
    static u8* getKindList(u32 kind, s32* outCount, s32* outStride);
    static u32 countPlaces(u16 kind);
    static CItemData* getKindItem(u32 kind, s16 index);
    static s32 countEmpty(u32 kind);
    static CItemData* findFreeItem(u32 kind, s16* pOut, u32 itemId);
    static u32 countItem(u16 itemId);
    static CItemData* findOrCreateItem(u16 itemId, s16* pOutIndex, u32 num, u32* pOutAdded);
    static CItemData* addItem(u16 itemId, u32 num);
    static CItemData* findItem(u32 itemId);
    static int compactKindList(u32 kind, s16* out, s32 capacity);
    static s32 renumberAges(u32 kind);
    static void renumberAllAges();
    static s32 compactAllKinds();
    static s32 returnHeldGem(u32 charId, u32 gem, s16* pOut);
    static s32 removeItem(u32 itemId, s32 count);

    /* 0x00000 */ CItemData mHeads[0xA3];
    /* 0x0211C */ CItemData mBodies[0xA3];
    /* 0x04238 */ CItemData mArms[0xA3];
    /* 0x06354 */ CItemData mWaists[0xA3];
    /* 0x08470 */ CItemData mLegs[0xA3];
    /* 0x0A58C */ CItemData mWeapons[0xA3];
    /* 0x0C6A8 */ u8 mCrystals[300 * 0x1C];
    /* 0x0E778 */ u8 mGems[300 * 0x10];
    /* 0x0FA38 */ u8 mArts[240 * 8];
    /* 0x101B8 */ u8 mCollects[300 * 8];
    /* 0x10B18 */ u8 mMaterials[300 * 8];
    /* 0x11478 */ u8 mValuables[200 * 8];
    // Gems in the held equipment, eight for each character.
    /* 0x11AB8 */ u8 mHeldGems[11 * 8][0x10];
    // Owner of each of them.
    /* 0x12038 */ CItemGemOwner mGemOwners[11 * 8];
    /* 0x120E8 */ u32 mMoney;
    /* 0x120EC */ u16 mSortTypes[0x0E];
    /* 0x12108 */ u32 mCharPlaceBits; // bit n: character n has brought its places
    /* 0x1210C */ u32 mHeldWeapons; // bit n: a weapon is held for the character n; the same for the five below
    /* 0x12110 */ u32 mExtraPlaces; // more places for each kind of equipment and the materials, 30 at most
    /* 0x12114 */ u16 mHeldHeads;
    /* 0x12116 */ u16 mHeldBodies;
    /* 0x12118 */ u16 mHeldArms;
    /* 0x1211A */ u16 mHeldWaists;
    /* 0x1211C */ u16 mHeldLegs;
};

extern CItemBlock* spItemBlock;

extern u16 sPlaceGivingChars[];

void buildCrystalName(ml::FixStr<64>& out, u32 state, u32 rank, u32 enemyId, u32 element, u32 cylinder, u32 skillId);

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

// The equipment that CItemBlock::compactAllKinds takes off the 13 characters (ids 1..13): six equipment slots each and up to eight gems
// (place in the item block, equipment slot, gem slot). Every array is indexed by the id itself,
// so row 0 is unused and row 13 runs one row past the end, as in retail (its
// CItemBlock::compactAllKinds has room for 0x30C bytes and no more). -1 is an
// empty entry.
struct CItemPartySlots {
    /* 0x000 */ s16 mSlots[13][6];
    /* 0x09C */ s16 mGemIds[13][8];
    /* 0x16C */ s16 mGemParts[13][8];
    /* 0x23C */ s16 mGemSlots[13][8];

    void takeEquipmentOff();
};

void CItem_lookupItemIdColumns(BdatHeader* h, u32 row);
void CItem_lookupNameColumns(BdatHeader* h, u32 row);
