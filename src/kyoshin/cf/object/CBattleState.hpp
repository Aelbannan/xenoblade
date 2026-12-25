#pragma once


#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"


namespace cf {
    class CAttackParam;
    class CfObjectActor;

    // Element of a status, an art or a crystal, as the "elem" and "atr_type" columns give it.
    enum Element {
        ELEMENT_NONE = 0,
        ELEMENT_FIRE = 4,
        ELEMENT_WATER = 5,
        ELEMENT_ELECTRIC = 6,
        ELEMENT_ICE = 7,
        ELEMENT_WIND = 8,
        ELEMENT_EARTH = 9
    };

    // One status given by equipped gems (writeArtsSlotIn).
    struct CBattleStateGem {
        CBattleStateGem() { memset(this, 0, sizeof(*this)); }

        u16 mSkill;    // 0x00 row of the skill list table
        u16 mAttrType; // 0x02 column atr_type
        u16 mStatusId; // 0x04 column rvs_status
        u16 mRate;     // 0x06
        s16 mValue;    // 0x08
        s16 mValue2;   // 0x0A gets the value instead of mValue when column val_type is set
        u16 mMax;      // 0x0C column max
        union {
            u16 unk0E; // 0x0E
            struct {
                u16 flag : 1;     // bit15
                u16 srcFlag : 1;  // bit14: source arts row bit0 (writeArtsSlotIn)
                u16 : 14;
            };
        };
    };

    // Statuses of the equipped gems, at most eight.
    struct CBattleStateGemTable {
        CBattleStateGemTable() { memset(entries, 0, sizeof(entries)); }

        bool isEmpty() const {
            for (int i = 0; i < 8; i++) {
                if (entries[i].mStatusId != 0) return false;
            }
            return true;
        }

        CBattleStateGem entries[8];
    };

    // A status or gem effect, 0x34 bytes. For the 0x68 statuses and the eight gem effects.
    struct CBattleStateEntry {
        u32 mGiverId;      // 0x00 object id of the actor that gave the status, 0 when shared by all
        // 0x04 what gave it: the arts of the move, or a number (a status id, 0 = nothing)
        union {
            CAttackParam* mSourceArts;
            u32 mSourceKey;
        };
        u32 mSource;       // 0x08 kind of source (0x2000 and 0x4000: gems)
        u16 mId;           // 0x0C row of the status list table
        s32 mValue;        // 0x10
        s16 mValue2;       // 0x14
        s16 mValue3;       // 0x16
        s16 mMaxValue;     // 0x18 limit of mValue, 0 = none
        s16 mRate;         // 0x1A percent chance
        f32 mTime;         // 0x1C whole duration in seconds
        f32 mTimeLeft;     // 0x20
        f32 mInterval;     // 0x24 seconds between two effects (poison, regeneration)
        f32 mIntervalLeft; // 0x28
        u16 mMoveSerial;   // 0x2C CActorMove::mSerial of the move that gave it
        u16 mGroup;        // 0x2E entries with the same number end together
        u32 mFlags;        // 0x30 1 = no time limit
    };
    // The statuses. A struct of its own: it is cleared in front of the gem effects, and copyStatusEntries copies it in
    // one piece.
    struct CBattleStateEntryList {
        CBattleStateEntryList() { memset(entries, 0, sizeof(entries)); }

        CBattleStateEntry entries[0x68];
    };

    // Size 0x15D4.
    class CBattleState {
    public:
        virtual CfObjectActor* getOwner();  //0x8 (base: null; actors return the container)
        virtual const CfObjectActor* getOwner() const;  //0xC
        virtual const char* getObjectName();  //0x10 (owner name pointer)
        virtual void enterStatusId(int val);  //0x14: status with default values and no time limit
        virtual void enterStatusEntry(CBattleStateEntry* entry);  //0x18: full enter-status pipeline (state machine + slot scan + copy)
        virtual void addGemEntry(CBattleStateEntry* entry);  //0x1C: one status of a gem, entries 96..103
        virtual void clearStatusId(u32 id);  // 0x20
        virtual void removeStatusEntry(CBattleStateEntry* entry);  //0x24: ends the status of entry
        virtual void removeStatusAt(int index);  //0x28: ends the status at an index
        virtual void removeKeyedEntries(CBattleStateEntry* arg); //0x2C: remove all slots with the same mGroup
        virtual void clearEntriesByMask(u32 mask); //0x30: purge main-array entries whose mFlags match the mask
        virtual void clearGemEntry(u32 id); //0x34: the gem entry with this id
        virtual CBattleStateEntry* getStatusSlot(int index); //0x38: base status array slot by int index (primitive behind 0x54)
        virtual CBattleStateEntry* getBuffSlot(unsigned long index); //0x3C: name-guess: entries 0..31, the statuses of kind 0
        virtual CBattleStateEntry* getDebuffSlot(unsigned long index); //0x40: name-guess: entries 32..63, the statuses of kind 1
        virtual CBattleStateEntry* getOtherSlot(int index); //0x44: entries 64..95
        virtual void notifyEntryUpdated(CBattleStateEntry* entry); //0x48: post-update notify (base is an empty stub)
        virtual void notifyEntryRemoved(CBattleStateEntry* entry = 0); //0x4C: called for every entry that is cleared
        virtual void UnkVirtualFunc19(); //0x50
        virtual CBattleStateEntry* getEntryByIndex(int index);  // 0x54: entry by index
        virtual cf::CBattleStateEntry* getBuffEntry(int index); //0x58: through getBuffSlot
        virtual cf::CBattleStateEntry* getDebuffEntry(int index); //0x5C: through getDebuffSlot
        virtual cf::CBattleStateEntry* getOtherEntry(int index); //0x60: through getOtherSlot
        virtual void copyStatusEntries(const CBattleStateEntryList* src);  // 0x64: copies all statuses
        virtual CBattleStateEntryList* getEntryArray();  // 0x68: the statuses
        virtual void setGemTable(const CBattleStateGemTable* table); //0x6C: statuses of the equipped gems (skill list table)
        virtual CBattleStateGemTable* getGemTable(); //0x70
        virtual CBattleStateGem* getGemRecord(unsigned long index);  // 0x74: gem effect by index
        virtual void clearGemEntries(); //0x78: all gem entries
        virtual void addAntiState(u32 flags); //0x7C: column anti_state
        virtual int hasAntiState(u32 id); //0x80: whether anti_state covers this status id
        virtual void addResiState(u32 flags); //0x84: column resi_state
        virtual int hasResiState(u32 id); //0x88: whether resi_state covers this status id

        CBattleState();

        int isStatusActive(u32 id);
        int countStatusEntries(u32 id);
        CBattleStateEntry* findStatusEntry(u32 id);
        CBattleStateEntry* lookupStatusEntry(u32 id);
        CBattleStateEntry* findTopStatusEntry(u32 id);
        CBattleStateEntry* matchStatusEntry(u32 id, u32 a, u32 b, u32 c);
        int hasStatusEntry(u32 id);

        u16 mAntiState;
        u16 mResiState;
        CBattleStateEntryList mStatus;     // +0x08..+0x1527
        // name-guess: ends the status whose id mHeldStatusId holds, if any.
        void clearHeldStatus() {
            if (mHeldStatusId != 0) {
                clearStatusId(mHeldStatusId);
            }
        }

        u32 mHeldStatusId;  // name-guess: the active status of kind 3
        // name-guess
        bool isStatusCue(u32 id) const { return mHeldStatusId == id; }
        CBattleStateGemTable mGems;
        u32 mStatusBits[(0x15D4 - 0x15AC) / 4]; // one bit per active status id
    };
}

// Battle-status / arts classifiers defined in CBattleState.cpp.
bool isBattleStatusKind0(int value);
bool isBattleEventKind3(int value);
int isArtsUsable(u32 id, u32 flag);

inline cf::CBattleStateGem* cf::CBattleState::getGemRecord(unsigned long index) {
    return &this->mGems.entries[index];
}
inline cf::CBattleStateGemTable* cf::CBattleState::getGemTable() { return &this->mGems; }
inline cf::CBattleStateEntryList* cf::CBattleState::getEntryArray() { return &this->mStatus; }
inline void cf::CBattleState::copyStatusEntries(const cf::CBattleStateEntryList* src) {
    mStatus = *src;
}
inline cf::CBattleStateEntry* cf::CBattleState::getOtherEntry(int index) {
    return this->getOtherSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getDebuffEntry(int index) {
    return this->getDebuffSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getBuffEntry(int index) {
    return this->getBuffSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::getEntryByIndex(int index) {
    return this->getStatusSlot(index);
}

bool isBattleStatusKind1(int value);
bool isBattleEventKind1(int id);
cf::Element classifyBattleCommand(int id);
bool isBattleStatusValid(unsigned int id);
