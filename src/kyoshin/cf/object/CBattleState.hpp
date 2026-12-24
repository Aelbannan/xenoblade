#pragma once


#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"


namespace cf {
    class CfObjectActor;
    // One status given by equipped gems (CtrlObjectParam_WriteArtsSlotIn).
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
                u16 srcFlag : 1;  // bit14: source arts row bit0 (CtrlObjectParam_WriteArtsSlotIn)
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

    // 0x34-byte slot layout used by addGemEntry's incoming
    // arg (r4) and by the 8-entry array at CBattleState+0x1388. Same struct
    // shape reused for both.
    struct CBattleStateEntry {
        u32 mGiverId;      // 0x00 object id of the actor that gave the status, 0 when shared by all
        u32 mSourceKey;    // 0x04 what gave it (address of the arts, or a status id)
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
    // The 0x68 status entries at CBattleState+0x8. Its own memset ctor runs
    // before the gem table's (retail __ct order), and copyStatusEntries
    // assigns it whole (0x2a4 x 8-byte copy loop).
    struct CBattleStateEntryList {
        CBattleStateEntryList() { memset(entries, 0, sizeof(entries)); }

        CBattleStateEntry entries[0x68];
    };

    // size: 0x15D4 (retail; CActorParam members start at 0x8+0x15D4 = 0x15DC).
    // The pointer formerly declared here as field_0x15D8 is actually
    // CActorParam::mStatusTable (object+0x15E0), NOT a CBattleState member.
    class CBattleState {
    public:
        // Slots 0x8/0xC/0x10/0x48/0x4C are overridden by CActorParam (which
        // re-declares them in its own vtable tail) and again by CfObjectActor;
        // 0x10 shares its name with CObjectParam's +0x40 slot so the one
        // CfObjectActor override serves both bases.
        virtual CfObjectActor* getOwner();  //0x8 (base: null; actors return the container)
        virtual const CfObjectActor* getOwner() const;  //0xC
        virtual const char* CObjectParam_getObjectName();  //0x10 (owner name pointer)
        virtual void enterStatusId(int val);  //0x14: status with default values and no time limit
        virtual void enterStatusEntry(CBattleStateEntry* entry);  //0x18: full enter-status pipeline (state machine + slot scan + copy)
        virtual void addGemEntry(CBattleStateEntry* entry);  //0x1C: one status of a gem, entries 96..103
        virtual void clearStatusId(u32 id);  //0x20 (retail fake-Fv ABI passes id in r4)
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
        virtual CBattleStateEntry* getEntryByIndex(int index); //0x54: indexed entry via slot 0x38, r3 passthrough
        virtual cf::CBattleStateEntry* getBuffEntry(int index); //0x58: through getBuffSlot
        virtual cf::CBattleStateEntry* getDebuffEntry(int index); //0x5C: through getDebuffSlot
        virtual cf::CBattleStateEntry* getOtherEntry(int index); //0x60: through getOtherSlot
        virtual void copyStatusEntries(const CBattleStateEntryList* src); //0x64: copy the whole 0x1520 status array from src (retail Fv)
        virtual CBattleStateEntryList* getEntryArray(); //0x68: base of the 0x68 status-entry array at +0x8 (retail Fv)
        virtual void setGemTable(const CBattleStateGem* src); //0x6C: statuses of the equipped gems (skill list table)
        virtual CBattleStateGemTable* getGemTable(); //0x70
        virtual void* getGemRecord(unsigned long index); //0x74: mGems staging record by index (retail Fv, index in r4)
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

        u16 mAntiState;
        u16 mResiState;
        CBattleStateEntryList mStatus;     // +0x08..+0x1527
        // name-guess: ends the status whose id mHeldStatusId holds, if any (inlined in
        // CfObjectImplPc::onBattleChange).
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

// Inline bodies: retail emits them once, in the first object with the vtable (CfObjectEne).
inline void* cf::CBattleState::getGemRecord(unsigned long index) {
    return &this->mGems.entries[index];
}
inline cf::CBattleStateGemTable* cf::CBattleState::getGemTable() { return &this->mGems; }
inline cf::CBattleStateEntryList* cf::CBattleState::getEntryArray() { return &this->mStatus; }
// us-800b0404: retail copies 0x1520 bytes (0x2a4 * 8) from src to this->mStatus.entries
// (offset 0x8) with a counted lwzu/stwu loop - full struct assignment of the
// 0x1520-byte block at CBattleState+0x8.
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
