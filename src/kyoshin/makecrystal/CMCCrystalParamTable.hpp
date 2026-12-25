#pragma once

#include <types.h>

// One skill of the crystals in the furnace, with its value.
class CMCCrystalBoxParam {
public:
    CMCCrystalBoxParam(u16 id = 0, u16 count = 0) {
        m0 = id;
        m2 = count;
        m4 = 0;
        m6 = 0;
        m7 = 0;
    }
    CMCCrystalBoxParam(const CMCCrystalBoxParam& other) {
        m0 = other.m0;
        m2 = other.m2;
        m4 = other.m4;
        m6 = other.m6;
        m7 = other.m7;
    }

    u16 m0;   // +0x00 crystal id
    u16 m2;   // +0x02 quantity
    u16 m4;   // +0x04 amount last added to m2 (setSlotCount)
    u8  m6;   // +0x06 flag
    u8  m7;   // +0x07 set by setSlotCount, cleared by sortSlots
};

// The skills of the crystals that were placed. CMCCrystalBox fills it and CModelDispMakeCrystal
// raises the values.
class CMCCrystalParamTable {
public:
    CMCCrystalParamTable() {
        mCount = 0;
        mItemId = 0;
        for (u8 i = 0; i < 32; i++) {
            mSlots[i] = CMCCrystalBoxParam();
        }
    }
    ~CMCCrystalParamTable() {}

    // name-guess
    CMCCrystalBoxParam& getSlot(u16 idx) { return mSlots[idx]; }

    void setSlotCount(u16 idx, u16 count, u16 added);
    void clearSlot(u16 idx);
    void refreshCount();
    void sortSlots();

    u8 mCount;                      // +0x00 used slots
    u8 mItemId;                     // +0x01 current item id byte
    CMCCrystalBoxParam mSlots[32];  // +0x02
};
