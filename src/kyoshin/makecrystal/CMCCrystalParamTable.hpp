#pragma once

#include <types.h>

// One skill of the crystals in the furnace, with its value.
class CMCCrystalBoxParam {
public:
    CMCCrystalBoxParam(u16 id = 0, u16 value = 0) {
        mSkillId = id;
        mValue = value;
        mAdded = 0;
        mHeat = 0;
        mRaised = 0;
    }
    CMCCrystalBoxParam(const CMCCrystalBoxParam& other) {
        mSkillId = other.mSkillId;
        mValue = other.mValue;
        mAdded = other.mAdded;
        mHeat = other.mHeat;
        mRaised = other.mRaised;
    }

    u16 mSkillId; // +0x00 name-guess
    u16 mValue;   // +0x02 sum over the crystals; name-guess
    u16 mAdded;   // +0x04 amount last added to mValue (setSlotValue); name-guess
    u8  mHeat;    // +0x06 1 once the value has reached 200, 2 from 300 on (RefreshSkillList); name-guess
    u8  mRaised;  // +0x07 name-guess: set by setSlotValue, cleared by sortSlots
};

// The skills of the crystals that were placed. CMCCrystalBox fills it and CModelDispMakeCrystal
// raises the values.
class CMCCrystalParamTable {
public:
    CMCCrystalParamTable() {
        mCount = 0;
        mRank = 0;
        for (u8 i = 0; i < 32; i++) {
            mSlots[i] = CMCCrystalBoxParam();
        }
    }
    ~CMCCrystalParamTable() {}

    // name-guess
    CMCCrystalBoxParam& getSlot(u16 idx) { return mSlots[idx]; }

    void setSlotValue(u16 idx, u16 value, u16 added);
    void clearSlot(u16 idx);
    void refreshCount();
    void sortSlots();

    u8 mCount;                      // +0x00 used slots
    u8 mRank;                       // +0x01 rank of the first crystal, name-guess
    CMCCrystalBoxParam mSlots[32];  // +0x02
};
