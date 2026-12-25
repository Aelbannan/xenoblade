#pragma once

#include <types.h>

struct CItemData;

// One crystal of the box: its place in the inventory and whether it is placed.
struct CMCCrystalDataEntry {
    s16 id;     // +0x00
    bool flag;  // +0x02

    CMCCrystalDataEntry() : id(-1), flag(false) {}
};

// The crystals of one rank, 30 to a page.
class CMCCrystalData {
public:
    CMCCrystalData();
    ~CMCCrystalData();

    void collectByTarget(u8 target);
    void setFlag(int idx, bool val);
    bool getFlag(u8 idx);
    int allFlagsSet();
    void nextPage();
    // name-guess: an empty list still shows one page.
    u8 getPageCount() { return limit ? limit : 1; }
    void prevPage();
    u16 getSubCategory(u8 idx);
    CItemData* getItemObject(u8 idx);

    char* getItemName(int idx);
    void swapEntry(CMCCrystalDataEntry* a, CMCCrystalDataEntry* b);
    void sortIdOrder();
    void sortKeyOrder();
    void sortCategoryOrder(int skillCategory);

    CMCCrystalDataEntry entries[0x400]; // +0x0000
    u16 count;                          // +0x1000 filled-entry count
    u8  category;                       // +0x1002 item category
    u8  limit;                          // +0x1003 page count
    s8  current;                        // +0x1004 current page
    // getItemName writes into `name`. Two arrays, because the class is copied as a 0x20-byte and a
    // 0x80-byte block here.
    char name[0x20];                    // +0x1005 getItemName buffer
    char nameExt[0x80];                 // +0x1025
};
