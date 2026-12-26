#pragma once

#include <types.h>

struct CItemData;

// One crystal of the box: its place in the inventory and whether it is placed.
struct CMCCrystalDataEntry {
    s16 id;     // +0x00
    bool placed; // +0x02

    CMCCrystalDataEntry() : id(-1), placed(false) {}
};

// The crystals of one rank, 30 to a page.
class CMCCrystalData {
public:
    CMCCrystalData();
    ~CMCCrystalData();

    void collectByRank(u8 rank);
    void setPlaced(int idx, bool isPlaced);
    bool isPlaced(u8 idx);
    int areAllPlaced();
    void nextPage();
    // name-guess: an empty list still shows one page.
    u8 getPageCount() { return pageCount ? pageCount : 1; }
    void prevPage();
    u16 getItemNo(u8 idx);
    CItemData* getItem(u8 idx);

    char* getItemName(int idx);
    void swapEntry(CMCCrystalDataEntry* a, CMCCrystalDataEntry* b);
    void sortByKind();
    void sortByAge();
    void sortBySkillCategory(int skillCategory);

    CMCCrystalDataEntry entries[0x400]; // +0x0000
    u16 count;                          // +0x1000 filled-entry count
    u8  category;                       // +0x1002 item category
    u8  pageCount;                      // +0x1003
    s8  page;                           // +0x1004 the page shown
    // getItemName writes into `name`. Two arrays, because the class is copied as a 0x20-byte and a
    // 0x80-byte block here.
    char name[0x20];                    // +0x1005 getItemName buffer
    char nameExt[0x80];                 // +0x1025
};
