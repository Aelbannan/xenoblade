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

// Item-box post-processing helper (used by CItem_createBoxContents).
extern "C" void func_8013E424(void* self, int a);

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


// Global item block base pointer (allocated once; freed by CItemBlock_free).
extern char* spItemBlock;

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
};

// Bitfield view over CItemData::field_00: bits 2-4 (LSB, i.e. MSB 27-29)
// are the item category. A category write re-reads the word (retail reloads
// before the rlwimi in CItemData_ensureCatPack). PPC bitfields allocate from the MSB.
struct ItemWordCat {
    u32 pad0 : 27;
    /* MSB bits 27-29 */ u32 mCat : 3;
    u32 pad1 : 2;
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

struct CItemData {
    /* 0x00 */ union {
        u32 field_00;
        CItemWord mWord;
    };
    /* 0x04 */ u8 field_04;
    /* 0x05 */ u8 field_05;
    /* 0x06 */ u8 field_06;
    /* 0x07 */ union {
        u8 field_07;
        CItemByte7 mByte7;
    };
    /* 0x08 */ u8 field_08[0x10];
    /* 0x18 */ union {
        u16 field_18;
        CItemHalf18 mHalf18;
    };
    /* 0x1A */ u16 field_1A;

    // Packs the item id, category and per-category row into the item word.
    void SetIdent(u32 id, u32 kind, u32 row) {
        mWord.mId = id;
        mWord.mKind = kind;
        mWord.mRow = row;
    }

    // Kind-9 items whose low state bits are both set (names show MNU_item
    // row 0x9C instead of their own).
    bool IsKind9State3() const {
        bool r = false;
        if (((field_00 >> 16) & 0xF) == 9 && (field_07 & 3) == 3) r = true;
        return r;
    }
};

// Item extension block (52 bytes): packed item word at 0x00, 8-byte sub
// records at 0x08, s16 entry array at 0x28 with u8 count at 0x30.
// CItemExt_getEntry returns mEntries[idx] when idx < mCount else 0;
// CItem_clearUsedSubs clears the 0x08 sub-records and the entries in place.
// Category-sized record copy (CItem.cpp); backs CItemExt's copy constructor.
void* CItem_copyRecordByCat(void* dst, const void* src);
// Record stride for an item category (CItem.cpp).
int CItem_catSize(u32 kind);

struct CItemExt {
    // Default ctor zeroes the flag halfword (+4) then the packed word (+0).
    CItemExt() {
        field_04 = 0;
        field_00 = 0;
    }
    // Copies only the category-sized prefix of the source record.
    CItemExt(const CItemExt& other) { CItem_copyRecordByCat(this, &other); }

    // Packs the item id, category and per-category row into the item word.
    void SetIdent(u32 id, u32 kind, u32 row) {
        mWord.mId = id;
        mWord.mKind = kind;
        mWord.mRow = row;
    }

    /* 0x00 */ union {
        u32 field_00;
        CItemWord mWord;
    };
    /* 0x04 */ u16 field_04;
    /* 0x06 */ u8 field_06;
    /* 0x07 */ union {
        u8 field_07;
        CItemByte7 mByte7;
    };
    /* 0x08 */ u8 field_08[0x20];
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
    /* 0x00 */ CItemExt mItems[4];
    /* 0xD0 */ u32 mCount;
    // mem-initializer form: CMenuGetItemMulti's ctor re-derives &mCount
    // after the record loop (retail 0x801B2690), which the body-assignment
    // form does not.
    CItemFour() : mCount(0) {}

    // Appends a copy of the category-sized prefix of rec.
    void Append(const CItemExt* rec) {
        CItemExt* dst = &mItems[mCount++];
        memcpy(dst, rec, (u32)CItem_catSize(rec->mWord.mKind));
    }
};

// Shared four-record item block used by CItem_openAreaEventBox / CItem_createBoxContents.
extern CItemFour lbl_eu_80573E18;
extern CItemFour lbl_eu_80573EEC;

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

// Window over the global item block (lbl_eu_806641B8). 0x10000 is the base of
// the per-slot region (CItemBlock_getKindSlot / CItemBlock_getSlotU16 index it), 0x12038 holds a
// u16 slot/sub-slot table, 0x120E8 the item-count word (CItemBlock_setCount),
// 0x120EC a u16 flag table (CItemBlock_getFlag120EC / CItemBlock_setFlag120EC), and 0x12108 the
// 32-bit counters.
struct CItemBlockCounters {
    u8 field_00000[0x10000];
    u8 field_10000[0x2038];
    /* 0x12038 */ u16 mSlots12038[1];  // grows: CItemBlock_getSlotU16 indexes (b + (a-1)*8) beyond [0]
    u8 field_1203A[0xAE];
    /* 0x120E8 */ u32 mCountE8;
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

// Item parameter block: u16 category/id word at 0x0C, u16 flags at 0x10,
// u16 halfword at 0x18.
struct CItemParam {
    u8 field_00[0xC];
    /* 0x0C */ union {
        u16 field_0C;
        CItemSlotFlags mSlot;
    };
    /* 0x0E */ u16 field_0E;
    /* 0x10 */ u16 field_10;
    u8 field_12[6];
    /* 0x18 */ u16 field_18_bit15 : 1;  // name-guess: retail +0x18 bit-15 setter/getter
    u16 field_18_low15 : 15;            // name-guess: retail +0x18 low-15 mask
};

// Object exposing an item size via its 4th virtual (vtable slot 0x14;
// MWCC leaves 2 reserved slots at 0x00/0x04 before user virtuals here).
// CItem_clearVtblBuf dispatches to slot 0x14 to size a memset of an output buffer.
struct CItemVtblSize {
    virtual void vf00() = 0;
    virtual void vf04() = 0;
    virtual void vf08() = 0;
    virtual u32 vf14() = 0;
};

// u16 flag table compared against the item kind by CItem_famFlag.
extern u16 sItemFamFlagTable[];

// Lazy-init guard flag and shared sort scratch buffer used by
// CItem_sortBuf / CItem_buildSortName (u8 at 0x00, u32 at 0x40).
extern s8 sItemSortBufInit;
struct CItemSortBuf {
    /* 0x00 */ u8 field_00;
    /* 0x01 */ u8 field_01[0x3F];
    /* 0x40 */ u32 field_40;
};
extern CItemSortBuf sItemSortBuf;

// Second lazy-init guard/buffer pair used by CItemData_fillSortBufA / CItemData_fillSortBufB
// (same layout as CItemSortBuf).
extern s8 sItemSortBufAInit;
extern s8 sItemSortBufBInit;
extern CItemSortBuf sItemSortBufA;
extern CItemSortBuf sItemSortBufB;

// Item-implementation classes returned by CItem_initItemImplInstances.
#include "kyoshin/cf/CItemImpl.hpp"

// Lazy item-impl accessor: returns the per-category impl instance for self.
CItemImpl* CItem_initItemImplInstances(CItemData* self);

// Item-slot initializer defined in kyoshin/cf/CItem.cpp.
extern "C" void CItem_initSlot(CItemData* self, u32 family, u32 row, u16 kind);


// Sort scratch filler shared with CItem_sortBuf (writes the u8 at 0x00 and
// the u32 at 0x40 of buf).
void CItem_buildSortName(CItemSortBuf* buf, u32 a, u32 b, u32 c, u32 d,
                              u32 e, u32 f);

// 68-byte string slot used by CItem_buildSortName's name building: a 0x40-byte
// string buffer plus a running length (the retail zeroes mStr[0]/mLen at the
// top of the function, then fills each slot via strlen/strcpy/strcat).
struct CItemNameBuf {
    /* 0x00 */ char mStr[0x40];
    /* 0x40 */ s32 mLen;
};

// CfGameManager data-id refresh (retail C-linkage name; the unity TU
// provides the definition).
extern "C" void syncItemGroups__Q22cf13CfGameManagerFv();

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
};

// Count the zero records in the CItemBlock_getKindList list for arg, minus the
// randomizer result when the category is in [2,8].
extern "C" s32 CItemBlock_countEmpty(u32 arg);

// Party item-slot table refresh (retail symbol unmangled - C linkage).
extern "C" void CItemParty_refreshSlots(CItemPartySlots* self);

// Compact one kind's record list into the out table (retail symbol
// unmangled - C linkage; the capacity argument is ignored by the callee).
extern "C" int CItem_compactRecList(u16 arg, u16* out, s32 capacity);

// Item-slot randomizer (size 0x144): counts non-empty slots for kind 3
// (per-slot u16 high-byte table) or the CItemBlock_testKindFlag family flags.
// C linkage: retail symbol is unmangled, so the call-site relocs must
// reference the plain name.
extern "C" s32 CItem_slotCnt(u32 arg);

// Item-roll helpers called by CItem_rollWeighted4's weighted dispatch (retail
// symbols unmangled - C linkage so call-site relocs use the plain names).
extern "C" s32 CItem_rollThreeColAlt(CItemFour* self, u32 a, u32 unused, void* c, u32 d);
extern "C" s32 CItem_rollTwoColPick(CItemFour* self, u32 a, u32 unused, void* c, u32 d, u32 e);

// Find a free record in the item-block list for arg (writes the record
// index to *pOut; retail symbol unmangled - C linkage).
extern "C" CItemExt* CItem_freeRec(u32 arg, s16* pOut, u32 family);

// Item record lookup by kind + entry id (defined in CItem.cpp; noinline in
// retail - call sites bl the out-of-line symbol).
extern "C" __declspec(noinline) CItemExt* CItem_kindPtr(u32 kind, s16 idx);

// Three-element sort helper used by CItem_introSort's median-of-3 pivot
// selection (retail symbol unmangled - C linkage).
extern "C" void CItem_sortMedian3(u32* a, u32* b, u32* c, int (**pCmp)(u32*, u32*));

// Recursive half-sort used by CItem_introSort's introsort loop (retail
// symbol unmangled - C linkage).
extern "C" void __declspec(noinline) CItem_introSortHalf(u32* base, u32* end,
                              int (**cmp)(u32*, u32*));

// Item-family BDAT resolver (unit-local): returns the BDAT file handle for
// family id v and writes the kind/row sub-ids into outA/outB. The retail
// return value is recovered from the CItemRec_lookup8C/CItemRec_twin88b call sites,
// which pass it straight to getBdatStringColumnValue. C linkage so the
// call-site reloc uses the plain retail name (PLAN.md §17.6). The first
// param is u32 so call sites pass the id unmasked (retail mr, not clrlwi).
extern "C" void* CItem_resolveFamilyBdat(u32 v, void* outA, void* outB);

// Character-data / equip-table helpers (defined in CtrlObjectParam.cpp):
// resolve the item instance for an equip slot, set an equip-slot entry, and
// the u16 row-table readers/writers used by the party item-slot refresh.
extern "C" u8* CtrlObjectParam_ResolveEquipItem(s16* arr, u32 idx);
extern "C" void func_8009DBF4(void* a, unsigned long b, void* c);


// CfGameManager party-inventory queries (defined in the CfGameManager unity
// TU, src/kyoshin/cf/CfGameManagerUnityHelpers.hpp): count/sum the items of
// a kind across the party members. The retail mangled names are kept as the
// plain C-linkage identifiers.
extern "C" u32 updatePlayerCameraLink__Q22cf13CfGameManagerFv(s32 playerIndex, u32 value);
extern "C" u32 isEffectListEmpty__Q22cf13CfGameManagerFv(s32 playerIndex, u32 value);

// Item-box engine helpers (defined in kyoshin/cf/CtrlObjectParam.cpp).
// func_8009EC9C returns the character-data block for a u16 character id;
// func_800A33C8 looks a character id up by comparing the given inventory
// slot against the party's equipment; func_800A30E4 syncs equipment state.
extern "C" void* func_8009EC9C(u32 index);
extern "C" s32 func_800A33C8(CItemExt* obj);
extern "C" void func_800A30E4(void* data);
