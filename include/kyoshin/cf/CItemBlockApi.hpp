#pragma once

#include <types.h>

struct CItemData;
struct BdatHeader;

// Owner of a gem socketed for a party member (one per member sub-slot):
// the equipment slot holding it (+1; 0 = empty) and the gem index inside it.
struct CItemGemOwner {
    /* 0x0 */ s8 mSlot;
    /* 0x1 */ s8 mGem;
};

// Item-family BDAT resolver: returns the family's BDAT handle and writes the
// kind/row sub-ids into outA/outB.
BdatHeader* getItemFamilyBdat(u32 v, u16* outA, u16* outB);
