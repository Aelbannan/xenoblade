#pragma once


#include <types.h>
#include <string.h>
#include "kyoshin/plugin/ocBdat.hpp"


namespace cf {
    class CfObjectActor;
    struct CBattleStateSrcEntry {
        CBattleStateSrcEntry() { memset(this, 0, sizeof(*this)); }

        u16 unk00; // 0x00
        u16 unk02; // 0x02
        u16 unk04; // 0x04 - id, copied into CBattleStateEntry::unk0C
        u16 unk06; // 0x06 - copied into CBattleStateEntry::unk1A
        s16 unk08; // 0x08 - sign-extended into CBattleStateEntry::unk10
        s16 unk0A; // 0x0A - copied into CBattleStateEntry::unk14
        u16 unk0C; // 0x0C - copied into CBattleStateEntry::unk18 (lhz in retail copies)
        union {
            u16 unk0E; // 0x0E - bit 0x8000 selects CBattleStateEntry::unk08
            struct {
                u16 flag : 1;     // bit15
                u16 srcFlag : 1;  // bit14: source arts row bit0 (CtrlObjectParam_WriteArtsSlotIn)
                u16 : 14;
            };
        };
    };

    // 8-record arts table copied verbatim to CBattleState::unk152C (0x80 bytes).
    struct CBattleStateArtsTable {
        CBattleStateArtsTable() { memset(entries, 0, sizeof(entries)); }

        bool isEmpty() const {
            for (int i = 0; i < 8; i++) {
                if (entries[i].unk04 != 0) return false;
            }
            return true;
        }

        CBattleStateSrcEntry entries[8];
    };

    // 0x34-byte slot layout used by CBattleState_addStagingEntry's incoming
    // arg (r4) and by the 8-entry array at CBattleState+0x1388. Same struct
    // shape reused for both (see MWCC_CASES sect.CBattleState_UnkVirtualFunc6).
    struct CBattleStateEntry {
        u32 unk00; // 0x00
        u32 unk04; // 0x04
        u32 unk08; // 0x08
        u16 unk0C; // 0x0C - id; also bit index into CBattleState::unk15AC
        s32 unk10; // 0x10 - clamped value
        s16 unk14; // 0x14
        s16 unk16; // 0x16
        s16 unk18; // 0x18 - lower clamp bound (0 == no lower clamp)
        s16 unk1A; // 0x1A
        f32 unk1C; // 0x1C
        f32 unk20; // 0x20
        f32 unk24; // 0x24
        f32 unk28; // 0x28
        u16 unk2C; // 0x2C
        u16 unk2E; // 0x2E
        u32 unk30; // 0x30
    };
    // The 0x68 status entries at CBattleState+0x8. Its own memset ctor runs
    // before the arts table's (retail __ct order), and CBattleState_copyStatusEntries
    // assigns it whole (0x2a4 x 8-byte copy loop).
    struct CBattleStateEntryList {
        CBattleStateEntryList() { memset(entries, 0, sizeof(entries)); }

        CBattleStateEntry entries[0x68];
    };

    // size: 0x15D4 (retail; CActorParam members start at 0x8+0x15D4 = 0x15DC).
    // The pointer formerly declared here as field_0x15D8 is actually
    // CActorParam::unk15E0 (object+0x15E0), NOT a CBattleState member.
    class CBattleState {
    public:
        // Slots 0x8/0xC/0x10/0x48/0x4C are overridden by CActorParam (which
        // re-declares them in its own vtable tail) and again by CfObjectActor;
        // 0x10 shares its name with CObjectParam's +0x40 slot so the one
        // CfObjectActor override serves both bases.
        virtual CfObjectActor* CBattleState_getOwner();  //0x8 (base: null; actors return the container)
        virtual const CfObjectActor* CBattleState_getOwner() const;  //0xC
        virtual void* CObjectParam_getParamPtr();  //0x10 (owner name pointer)
        virtual void CBattleState_setBattleParam(int val);  //0x14 - takes int 0x35 in CtrlObjectParam (retail li r4,0x35)
        virtual void CBattleState_enterStatusEntry(CBattleStateEntry* entry);  //0x18: full enter-status pipeline (state machine + slot scan + copy)
        virtual void CBattleState_addStagingEntry(CBattleStateEntry* entry);  //0x1C: bitfield set + 8-slot staging match/clamp/fill
        virtual void CBattleState_clearStatusId(u32 id);  //0x20 (retail fake-Fv ABI passes id in r4)
        virtual void CBattleState_applyEventEntry(CBattleStateEntry* entry);  //0x24
        virtual void CBattleState_reapplyStatusEntry(int index);  //0x28
        virtual void CBattleState_removeKeyedEntries(CBattleStateEntry* arg); //0x2C: remove all slots sharing the unk2E key
        virtual void CBattleState_clearEntriesByMask(u32 mask); //0x30: purge main-array entries whose unk30 matches the mask
        virtual void CBattleState_clearStagingEntry(u32 id); //0x34: clear the one staging slot whose id matches (retail Fv, id in r4)
        virtual CBattleStateEntry* CBattleState_getStatusSlot(int index); //0x38: base status array slot by int index (primitive behind 0x54)
        virtual CBattleStateEntry* CBattleState_fetchStatusSlot(unsigned long index); //0x3C: base status array slot by ulong index (primitive behind 0x58)
        virtual CBattleStateEntry* CBattleState_getEventSlot(unsigned long index); //0x40: event-window slot (entries[32..]) by ulong index (primitive behind 0x5C)
        virtual CBattleStateEntry* CBattleState_readStatusSlot(int index); //0x44: upper status-window slot (entries[64..]) by int index (primitive behind 0x60)
        virtual void CBattleState_notifyEntryUpdated(CBattleStateEntry* entry); //0x48: post-update notify (base is an empty stub)
        virtual void CBattleState_getLinkedActorId(CBattleStateEntry* entry = 0); //0x4C
        virtual void CBattleState_UnkVirtualFunc19(); //0x50
        virtual CBattleStateEntry* CBattleState_getEntryByIndex(int index); //0x54: indexed entry via slot 0x38, r3 passthrough
        virtual cf::CBattleStateEntry* CBattleState_fetchStatusEntry(int index); //0x58
        virtual cf::CBattleStateEntry* CBattleState_getEventEntry(int index); //0x5C
        virtual cf::CBattleStateEntry* CBattleState_getStatusEntry(int index); //0x60
        virtual void CBattleState_copyStatusEntries(const CBattleStateEntryList* src); //0x64: copy the whole 0x1520 status array from src (retail Fv)
        virtual CBattleStateEntryList* CBattleState_getEntryArray(); //0x68: base of the 0x68 status-entry array at +0x8 (retail Fv)
        virtual void CBattleState_applyArtsTable(const CBattleStateSrcEntry* src); //0x6C: stage 8 arts-table records + raw copy to unk152C
        virtual CBattleStateArtsTable* CBattleState_getStatusBlock(); //0x70
        virtual void* CBattleState_getStagingRecord(unsigned long index); //0x74: unk152C staging record by index (retail Fv, index in r4)
        virtual void CBattleState_clearStagingEntries(); //0x78: clear the 8 staging slots + dead-id status bits
        virtual void CBattleState_addStatusBits4(u32 flags); //0x7C: OR flags into the +0x4 status halfword (retail Fv)
        virtual int CBattleState_getEventMask(u32 id); //0x80: event-id to bit mask (0 = unknown)
        virtual void CBattleState_addStatusBits6(u32 flags); //0x84: OR flags into the +0x6 status halfword (retail Fv)
        virtual int CBattleState_getStatusMask(u32 id); //0x88: status-id to bit mask on unk6 (twin of 0x80 getEventMask)

        CBattleState();

        int CBattleState_isStatusActive(u32 id);
        int CBattleState_countStatusEntries(u32 id);
        CBattleStateEntry* CBattleState_findStatusEntry(u32 id);
        CBattleStateEntry* CBattleState_lookupStatusEntry(u32 id);
        CBattleStateEntry* CBattleState_findTopStatusEntry(u32 id);
        CBattleStateEntry* CBattleState_matchStatusEntry(u32 id, u32 a, u32 b, u32 c);

        u16 unk4;
        u16 unk6;
        CBattleStateEntryList mStatus;     // +0x08..+0x1527
        // name-guess: ends the status whose id unk1528 holds, if any (inlined in
        // CfObjectImplPc::onBattleChange).
        void clearHeldStatus() {
            if (unk1528 != 0) {
                CBattleState_clearStatusId(unk1528);
            }
        }

        u32 unk1528;
        // name-guess
        bool isStatusCue(u32 id) const { return unk1528 == id; }
        CBattleStateArtsTable unk152C;
        u32 unk15AC[(0x15D4 - 0x15AC) / 4];
    };
}

// Battle-status / arts classifiers defined in CBattleState.cpp.
bool isBattleStatusKind0(int value);
bool isBattleEventKind3(int value);
int isArtsUsable(u32 id, u32 flag);

// Inline bodies: retail emits them once, in the first object with the vtable (CfObjectEne).
inline void* cf::CBattleState::CBattleState_getStagingRecord(unsigned long index) {
    return &this->unk152C.entries[index];
}
inline cf::CBattleStateArtsTable* cf::CBattleState::CBattleState_getStatusBlock() { return &this->unk152C; }
inline cf::CBattleStateEntryList* cf::CBattleState::CBattleState_getEntryArray() { return &this->mStatus; }
// us-800b0404: retail copies 0x1520 bytes (0x2a4 * 8) from src to this->mStatus.entries
// (offset 0x8) with a counted lwzu/stwu loop - full struct assignment of the
// 0x1520-byte block at CBattleState+0x8.
inline void cf::CBattleState::CBattleState_copyStatusEntries(const cf::CBattleStateEntryList* src) {
    mStatus = *src;
}
inline cf::CBattleStateEntry* cf::CBattleState::CBattleState_getStatusEntry(int index) {
    return this->CBattleState_readStatusSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::CBattleState_getEventEntry(int index) {
    return this->CBattleState_getEventSlot(index);
}
inline cf::CBattleStateEntry* cf::CBattleState::CBattleState_fetchStatusEntry(int index) {
    return this->CBattleState_fetchStatusSlot(index);
}
// UVF13 is Fi; keep r4 live into the callee (0x10-byte bctr).
inline cf::CBattleStateEntry* cf::CBattleState::CBattleState_getEntryByIndex(int index) {
    return this->CBattleState_getStatusSlot(index);
}
