#pragma once

#include "kyoshin/cf/CfBdat.hpp"

#include "kyoshin/cf/CItemBlockApi.hpp"
#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// BDAT row base/count helpers (used by CItem_createBoxContents's item-box scan).
u32 Bdat_GetRowBase_B41C(void* bdat);
extern "C" u32 Bdat_GetMaxRow_B1EC(void* bdat);

// Variadic format helper (MWCC emits the crclr cr1eq varargs marker before
// the call; C linkage keeps the call-site reloc on the plain name).
extern "C" int sprintf(char*, const char*, ...);

// Global BDAT handles used by CItemRec_packFromBdat's lookups.

// BDAT handle used by CItem_rollBoxEntry's item-box creation lookups.

// BDAT handle used by CItem_createBoxContents's item-box creation lookups.

// BDAT handle used by CItem_rollWeighted4B's random-roll lookups.

// BDAT handles used by CItem_buildSortName's per-family item-name lookups (a==2
// path picks one of the three by the c argument).

// BDAT handle used by CItem_rollForced's item-roll loop.

// BDAT handles selected by CItem_reCount's category dispatch (cat==2 picks
// ::cf::CfBdat::spItmWpnListFileData, cat in [4,8] picks ::cf::CfBdat::spItmEquipListFileData).
// BDAT handles selected by CItem_resolveFamilyBdat's category dispatch (cases 2..7).

// BDAT handle used by CItem_refRow2's slot refresh lookups.

// BDAT handle used by CItem_rollWeighted4's weighted random-roll lookups.


// Rebuild the item-box tables / clear the per-slot counts (CItem.cpp).
s32 CItem_rebuildBoxTables();
void CItemBlock_clearSlotCnt();

// Per-category name tables indexed by (itemWord >> 7) & 7.
extern const char* sItemNameTableA[7];
extern const char* sItemNameTableB[7];
extern const char* sItemNameTableC[7];

// 4-byte .sdata column-name pointer globals (retail reads them with a plain
// lwz sym@sda21(r0) - d-form r0 is the literal-zero base, not an index).
extern const char* sItemNameColumnA;
extern const char* sItemNameColumnB;

// u8 min/max pair table indexed by CItem_refRow2's slot-size roll. Fixed
// size keeps it sdata-eligible (an incomplete array type is not, so MWCC
// would emit lis/addi instead of the retail li sym@sda21).
struct CItemSlotSizeRange {
    u8 min;
    u8 max;
};
extern CItemSlotSizeRange sItemSlotSizeRange[4];

// Introsort depth counters (CItem_introSort / CItem_introSortHalf pivot-sample
// jitter - each recursive helper keeps its own counter).
extern s32 sItemIntroSortDepth;
extern s32 sItemIntroSortHalfDepth;

// Item-name prefix string used by CItem_buildSortName's per-language name
// concatenation (copied to the prefix buffer, then appended in language-
// specific order). Fixed size keeps it sdata-eligible (an incomplete array
// type is not, so MWCC would emit lis/addi instead of the retail li
// sym@sda21). Retail bytes C2 B6 00 (UTF-8 pilcrow).
extern char sItemSortNamePrefix[3];

// Column-name string pointers mutated by CItem_rollSubColumns: the last character
// of each pointed-to string is replaced with '1'..'8' per loop iteration.
extern char* sSubColumnsColumnA;
extern char* sSubColumnsColumnB;

// Column-name string pointers mutated by CItem_rollTwoCol / CItem_rollTwoColAlt: the
// last character of each pointed-to string is replaced with '1'..'8' per
// loop iteration (same pattern as the CItem_rollSubColumns pair).
extern char* sTwoColColumnA;
extern char* sTwoColColumnB;
extern char* sTwoColAltColumnA;
extern char* sTwoColAltColumnB;

// Column-name string pointers mutated by CItem_rollForced: the last character
// of each pointed-to string is replaced with '1'..'4' per loop iteration.
extern char* sForcedColumnA;
extern char* sForcedColumnB;

// Column-name string pointers mutated by CItem_rollThreeCol: the last character
// of each pointed-to string is replaced with '1'..'4' per loop iteration
// (three columns per iteration).
extern char* sThreeColColumnA;
extern char* sThreeColColumnB;
extern char* sThreeColColumnC;

// Column-name string pointers mutated by CItem_rollThreeColAlt: the last character
// of each pointed-to string is replaced with '1'..'4' per loop iteration
// (three columns per iteration).
extern char* sThreeColAltColumnA;
extern char* sThreeColAltColumnB;
extern char* sThreeColAltColumnC;

// Column-name string pointer mutated by func_80156350: the last character
// of the pointed-to string is replaced with '1'.. per loop iteration.
extern char* sItemSingleColumn;

// Column-name string pointers mutated by CItem_rollTwoColPick: the last character
// of each pointed-to string is replaced with '1'/'2' per loop iteration.
extern char* sTwoColPickColumnA;
extern char* sTwoColPickColumnB;

// Lazy strlen-1 cache + init flag for the CItem_rollTwoCol / CItem_rollTwoColAlt
// column-string mutation (computed once from the BC/D0 strings).
extern s32 sTwoColLen;
extern s8 sTwoColLenInit;
extern s32 sTwoColAltLen;
extern s8 sTwoColAltLenInit;

// Lazy strlen-1 cache + init flag for the CItem_rollThreeCol / CItem_rollThreeColAlt
// column-string mutation (computed once from the B0/C4 strings).
extern s32 sThreeColLen;
extern s8 sThreeColLenInit;
extern s32 sThreeColAltLen;
extern s8 sThreeColAltLenInit;

// Lazy strlen-1 cache + init flag for the CItem_rollTwoColPick column-string
// mutation (computed once from the A8/AC strings).
extern s32 sTwoColPickLen;
extern s8 sTwoColPickLenInit;

// ---------------------------------------------------------------------------
// Item data types (unit kyoshin/cf/CItem)
// ---------------------------------------------------------------------------

// Packed item word at +0x00 of every item record. PPC bitfields allocate
// from the MSB: the item id is the top 12 bits (retail `srwi 20`).
struct CItemWord {
    /* bits  0-11 */ u32 mId : 12;    // item family id (ITM itemList row)
    /* bits 12-15 */ u32 mKind : 4;   // item category (CItem_catSize key)
    /* bits 16-26 */ u32 mRow : 11;   // per-category BDAT row
    /* bits 27-29 */ u32 mCat : 3;    // rank / sub-category
    /* bits 30-31 */ u32 mLow : 2;
};

// Byte +0x07 of an item record: 6-bit attribute type over 2 state bits.
struct CItemByte7 {
    u8 mAtr : 6;
    u8 mState : 2;
};

// 16-bit slot entry (gem/skill slots, CItemRec +4): 12-bit id, 3-bit rank, flag.
struct CItemSlotFlags {
    u16 hi : 12;
    u16 rank : 3;
    u16 lo : 1;
};

// Packed word of an 8-byte CItemRec: 11/11/3/7 bit fields.
struct CItemRecWord {
    u32 mA : 11;
    u32 mB : 11;
    u32 mC : 3;
    u32 mD : 7;
};

// 8-byte item record written by CItemRec_packFromBdat (u32 packed word + u16 flags).
struct CItemRec {
    /* 0x00 */ union {
        u32 field_00;
        CItemRecWord mWord;
    };
    /* 0x04 */ union {
        u16 field_04;
        CItemSlotFlags mSlot;
    };

    bool isEnabled() const;
    void packFromBdat(u32 a, u16 b, u32 c, u32 d);
};

// ---------------------------------------------------------------------------
// Item data types (unit kyoshin/cf/CItem)
// ---------------------------------------------------------------------------

// Item record: 32-bit packed word at 0x00, record buffer at 0x08.
// CItemData_setCatAndPack / CItemData_setRowAndPack pack bitfields into field_00; CItemRec_packFromBdat
// fills the 8-byte record at field_08.
struct CItemHalf18 {
    u16 mFlag : 1;
    u16 mVal : 15;
};

// Crystal record body (+0x08..0x17, kind 9): four skill slots (id + rank),
// the drop-list row, the four per-slot skill values and the "crs_type" byte.
struct CItemCrystalBody {
    /* 0x08 */ CItemSlotFlags mSkills[4];
    /* 0x10 */ u16 mDropRow;
    /* 0x12 */ u8 mSkillValues[4];
    /* 0x16 */ u8 mCrystalType;
    /* 0x17 */ u8 field_17;
};


// Category-sized record copy (CItem.cpp); backs CItemData's copy constructor.
void* CItem_copyRecordByCat(void* dst, const void* src);
// Record stride for an item category (CItem.cpp).
int CItem_catSize(u32 kind);

// Item record (52 bytes): packed item word at 0x00, flags at 0x04-0x07, the
// category body at 0x08, gem-slot entries at 0x28 with their count at 0x30.
// Inventory tables store each record at its category size (CItem_catSize).
struct CItemData {
    // Default ctor zeroes the flag halfword (+4) then the packed word (+0).
    CItemData() {
        mHalf04 = 0;
        field_00 = 0;
    }
    // Copies only the category-sized prefix of the source record.
    CItemData(const CItemData& other) { CItem_copyRecordByCat(this, &other); }
    // Copies only the category-sized prefix of the source record (CItem.cpp).
    CItemData& operator=(const CItemData& other);

    // Packs the item id, category and per-category row into the item word.
    void SetIdent(u32 id, u32 kind, u32 row) {
        mWord.mId = id;
        mWord.mKind = kind;
        mWord.mRow = row;
    }
    u8 getSlotNum() const { return mCount; }
    // Rank/sub-category bits of the item word. Const read: retail reloads the
    // word before a following rank store (const and non-const loads do not CSE).
    u32 getItemCat() const { return mWord.mCat; }
    s16 getSlotGemId(s32 idx) { s16 v = 0; if (idx < getSlotNum()) v = mEntries[idx]; return v; }
    void clearSlotGems();
    CItemData* slotRec(s32 idx);
    // Recount the gem slots from the family's "jwl_slot" column.
    void reCount();

    // Rank through the item's impl (defined after CItem_initItemImplInstances).
    // Retail callers narrow the virtual's u32 to u16 right after the call
    // (clrlwi 16) and only then to u8, which is this inline's return type.
    u16 getRank();
    // Skill id/value through the item's impl (same shape as getRank).
    u16 getSkillId();
    int getSkillValue();

    // Kind-9 items whose low state bits are both set (names show MNU_item
    // row 0x9C instead of their own).
    bool IsKind9State3() const {
        bool r = false;
        if (mWord.mKind == 9 && mByte7.mState == 3) r = true;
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
    CItemData* lookupOrAlloc(s16* pOut);
    void initSlot(u32 family, u32 row, u16 kind);
    // Item family id (top 12 bits of the item word); out of line in CfGameManager.cpp.
    u32 getItemId();

    /* 0x00 */ union {
        u32 field_00;
        CItemWord mWord;
    };
    /* 0x04 */ union {
        u16 mHalf04;  // kept across CItemData_initFromFamily's record clear
        struct {
            u8 field_04;
            u8 field_05;
        };
    };
    /* 0x06 */ u8 field_06;
    /* 0x07 */ union {
        u8 field_07;
        CItemByte7 mByte7;
    };
    // Category body: records are stored at the category's size (CItem_catSize),
    // so only the body of the record's kind is valid.
    /* 0x08 */ union {
        u8 field_08[0x20];
        CItemRec mGem;              // kessyou (kind 3): the gem's skill record
        CItemCrystalBody mCrystal;  // crystal (kind 9)
        CItemRec mGems[4];          // equip: the gem record socketed in each slot
        struct {
            u8 _08[0x10];
            /* 0x18 */ union {
                u16 field_18;
                CItemHalf18 mHalf18;
            };
            /* 0x1A */ u16 field_1A;
        };
    };
    /* 0x28 */ s16 mEntries[4];
    /* 0x30 */ u8 mCount;
    /* 0x31 */ u8 field_31;
    /* 0x32 */ u8 field_32;
    /* 0x33 */ u8 field_33;
};

// Four 52-byte item records followed by a u32 count (stride 0x34; count at
// 0xD0). CItem_refreshFourRec refreshes each record in place.
// The user-provided constructor (zeroes each record's packed word + flag
// halfword and the count) makes the globals non-trivial, which is what
// generates retail's sinit_8015B9D8 static initializer.
struct CItemFour {
    /* 0x00 */ CItemData mItems[4];
    /* 0xD0 */ u32 mCount;
    // mem-initializer form: CMenuGetItemMulti's ctor re-derives &mCount
    // after the record loop (retail 0x801B2690), which the body-assignment
    // form does not.
    CItemFour() : mCount(0) {}

    // Appends a copy of the category-sized prefix of rec.
    void Append(const CItemData* rec) {
        CItemData* dst = &mItems[mCount++];
        memcpy(dst, rec, (u32)CItem_catSize(rec->mWord.mKind));
    }

    s32 rollTwoColPick(u32 a, u32 unused, BdatFileData* c, u32 d, u32 e);
    s32 rollThreeCol(u32 a, u32 unused, void* c, u32 d);
    s32 rollThreeColAlt(u32 a, u32 unused, BdatFileData* c, u32 d);
    s32 rollTwoCol(u32 a, u32 unused, void* c, u32 d);
    s32 rollTwoColAlt(u32 a, u32 unused, void* c, u32 d);
    s32 rollSubColumns(u32 item, u32 count, void* handle, u32 x);
    void rollForced(u32 row, s32 maxCount, u32 forceA, u32 randomize, u32 forceB);
    void rollWeighted4B(u32 item, u32 count);
    void refreshFourRec();
};

// Shared four-record item block used by CItem_openAreaEventBox / CItem_createBoxContents.
extern CItemFour sItemFourBlock;
extern CItemFour sCItemFourSharedBlock;
// Battle-drop entry points over sCItemFourSharedBlock (CItem.cpp).
s32 CItem_rollBoxEntry(s32 type, u32 row);
void CItem_openAreaEventBox(s32 kind, u32 row);
s32 CItem_createBoxContents(u32 id);
void CItem_clearSharedBox();

// Scratch item record built by CItem_rollTwoCol / CItem_rollTwoColAlt (52 bytes):
// packed word at 0x00 and u16 at 0x04 - the retail initializes both to zero
// (stw + sth) before the bulk 0x34 memset.
struct CItemScratch {
    /* 0x00 */ u32 field_00;
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u8 field_06[46];
};

// Indirect u16-id holder used by the CItemFamily_cmpId comparator (returns 1 when
// a->mpFamily->mId < b->mpFamily->mId).
struct CItemFamily {
    u8 field_00[4];
    /* 0x04 */ u16 mId;
};

struct CItemFamilyRef {
    /* 0x00 */ CItemFamily* mpFamily;
};

// Per-kind family record sorted by __dt__801589BC: family descriptor pointer
// at 0x00, u16 rank written by the sorter at 0x04.
struct CItemFamilyRec {
    /* 0x00 */ CItemFamily* mpFamily;
    /* 0x04 */ u16 mRank;
};

// Scratch buffer allocated by __dt__801589BC (0x644 bytes): up to 0x190
// collected record pointers, then the count word at 0x640.
struct CItemFamilyBuf {
    /* 0x000 */ CItemFamilyRec* mRecs[0x190];
    /* 0x640 */ s32 mCount;
};

// Sort the pointer range [base, end) using the CItemFamily_cmpId comparator
// (retail symbol unmangled - C linkage). The comparator receives element
// slot addresses; callers pass a record-typed callback whose first field
// aliases the stored pointer.
void CItem_introSort(u32* base, u32* end,
                              int (*cmp)(u32*, u32*));

// Comparator used by __dt__801589BC's sort: 1 when a's family id < b's.
u32 CItemFamily_cmpId(CItemFamilyRec* a, CItemFamilyRec* b);

// Global item inventory (spItemBlock; 0x12120 bytes from MEM2, saved
// verbatim by CfNandManager). Records are stored at their category size
// (CItem_catSize): the six equipment kinds hold full 0x34-byte CItemData
// records, the other kinds pack shorter record prefixes. Each equipment table
// holds 0xA3 records; CItemBlock_getKindSlot addresses entry idx + 0x96 for
// party member idx (1..11). CItemBlock_getKindList hands the per-kind tables
// out as raw byte ranges with their stride.
struct CItemBlock {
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
    /* 0x120EC */ u16 mFlags120EC[0x0E];
    /* 0x12108 */ u32 mCount08;
    /* 0x1210C */ u32 mCount0C;
    /* 0x12110 */ u32 mCount10;
    /* 0x12114 */ u16 mFlag14;
    /* 0x12116 */ u16 mFlag16;
    /* 0x12118 */ u16 mFlag18;
    /* 0x1211A */ u16 mFlag1A;
    /* 0x1211C */ u16 mFlag1C;
};

// Global item block (allocated once; freed by CItemBlock_free).
extern CItemBlock* spItemBlock;

// u16 flag table compared against the item kind by CItem_famFlag.
extern u16 sItemFamFlagTable[];

// Lazy-init guard flag and shared sort scratch buffer used by
// ItemCrystalImpl::getName / CItem_buildSortName (name string + its length).
extern s8 sItemSortBufInit;
struct CItemSortBuf {
    /* 0x00 */ char mStr[0x40];  // built display name (crystal getName result)
    /* 0x40 */ u32 mLen;

    void buildSortName(u32 a, u32 b, u32 c, u32 d, u32 e, u32 f);
};
extern CItemSortBuf sItemSortBuf;

// Lazy-init guard/buffer pairs used by ItemDropCrystalImpl::getName / ItemPurifyCrystalImpl::getName
// (same layout as CItemSortBuf).
extern s8 sItemSortBufAInit;
extern s8 sItemSortBufBInit;
extern CItemSortBuf sItemSortBufA;
extern CItemSortBuf sItemSortBufB;

// Item-implementation classes returned by CItem_initItemImplInstances.
#include "kyoshin/cf/CItemImpl.hpp"

// Lazy item-impl accessor: returns the per-category impl instance for rec.
CItemImpl* CItem_initItemImplInstances(CItemData* rec);

inline u16 CItemData::getRank() {
    return CItem_initItemImplInstances(this)->getRank(this);
}

inline u16 CItemData::getSkillId() {
    return CItem_initItemImplInstances(this)->getSkillId(this);
}

inline int CItemData::getSkillValue() {
    return CItem_initItemImplInstances(this)->getSkillValue(this);
}


// 68-byte string slot used by CItem_buildSortName's name building: a 0x40-byte
// string buffer plus a running length (the retail zeroes mStr[0]/mLen at the
// top of the function, then fills each slot via strlen/strcpy/strcat).
struct CItemNameBuf {
    /* 0x00 */ char mStr[0x40];
    /* 0x40 */ s32 mLen;
};

// Console language id (0..6): CDeviceSC::getLanguage from
// monolib/device/CDeviceSC.hpp.

// ---------------------------------------------------------------------------
// Party item-slot bookkeeping table (CItemParty_refreshSlots)
// ---------------------------------------------------------------------------

// Per-party inventory/equip-slot tables refreshed by CItemParty_refreshSlots: the 13
// characters (ids 1..13) each own six equip slots (u16 at +0x0C, row stride
// 0xC) and up to eight parallel (item id, slot, sub-index) tuples stored in
// the three u16 arrays at +0xAC / +0x17C / +0x24C (row stride 0x10). The
// entries are signed so the retail's `li r31, -1` clear value materialises
// as a signed -1 (u16 fields would force a lis/subi 0xFFFF pair).
struct CItemPartySlots {
    u8 pad_00[0xC];
    /* 0x0C */ s16 mSlots[13][6];
    u8 pad_A8[4];
    /* 0xAC */ s16 mArr1[13][8];
    /* 0x17C */ s16 mArr2[13][8];
    /* 0x24C */ s16 mArr3[12][8];
    /* 0x30C */ u8 pad_30C[8];

    void refreshSlots();
};


// Compact one kind's record list into the out table
// (the capacity argument is ignored by the callee).
int CItem_compactRecList(u32 arg, s16* out, s32 capacity);


// Find a free record in the item-block list for arg (writes the record
// index to *pOut).
CItemData* CItem_freeRec(u32 arg, s16* pOut, u32 family);



// Three-element sort helper used by CItem_introSort's median-of-3 pivot
// selection.
void CItem_sortMedian3(u32* a, u32* b, u32* c, int (**pCmp)(u32*, u32*));

// Recursive half-sort used by CItem_introSort's introsort loop.
void __declspec(noinline) CItem_introSortHalf(u32* base, u32* end,
                              int (**cmp)(u32*, u32*));


// Character-data / equip-table helpers (defined in CtrlObjectParam.cpp):
// resolve the item instance for an equip slot, set an equip-slot entry, and
// the u16 row-table readers/writers used by the party item-slot refresh.
namespace cf { struct CtrlObjectParamEquipStats; }


// CfGameManager party-inventory queries (defined in the CfGameManager unity
// TU, src/kyoshin/cf/CfGameManagerUnityHelpers.hpp): count/sum the items of
// a kind across the party members. The retail mangled names are kept as the
// plain C-linkage identifiers.

// Item record / slot helpers (CItem.cpp).
void CItem_lookupItemIdColumns(BdatFileData* h, u32 row);
void CItem_lookupNameColumns(BdatFileData* h, u32 row);
void CItemBlock_addSlotCount(u32 x);
s32 CItem_clearCharSubSlot(u32 charId, u32 sub, s16* pOut);
// Item-block teardown and per-kind flag / rank helpers (CItem.cpp).
void CItemBlock_free();
extern "C" void __dt__801570F0();
u32 CItemBlock_setKindFlag(u32 v, u32 set, u32 kind);
void CItem_rerankAllKinds();

