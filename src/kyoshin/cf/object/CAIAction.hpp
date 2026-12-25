#pragma once

#include <types.h>
#include "kyoshin/cf/CArtsParam.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include <string.h>
#include "monolib/util/FixStr.hpp"
#include "kyoshin/cf/object/CAIActionSlot.hpp"
#include "kyoshin/code_8025FB10.hpp"
#include "kyoshin/cf/CfWeather.hpp"

namespace cf {

class CAttackParam;

// 0xC-byte AI action sub-entry (installed via CAIAction::storeEntry).
struct CAIActionSubEntry {
    u8 mSet;           // 0x00
    u8 _01;            // 0x01 (unused)
    u8 mTargetFilter;  // 0x02
    u8 mTarget;        // 0x03
    u8 mCheckTarget;   // 0x04
    u8 mCheckFilter;   // 0x05
    u8 mCond1;         // 0x06
    u8 mCondValue1;    // 0x07
    u8 mCond2;         // 0x08
    u8 mCondValue2;    // 0x09
    u8 mType;          // 0x0A
    u8 mRate;          // 0x0B
};



// Variable-length AI config table entry (stride 0x16 + actionCount * 0xC).
struct CAIActionTableEntry {
    u8 id;                   // 0x00 - selection id
    u8 field_01;             // 0x01
    u16 artsId;              // 0x02 - stored byte-swapped; matched vs owner
                             //        mOwner->mDataIndex (or 0)
    char name[0x10];         // 0x04 - art name
    u8 actionCount;          // 0x14
    u8 field_15;             // 0x15
    CAIActionSubEntry actions[1]; // 0x16 - variable
};

// AI config table header (*gAIActionTable).
struct CAIActionTable {
    u16 count;                     // 0x00
    CAIActionTableEntry entries[1]; // 0x02 - variable
};


// Sub-object at CAIAction+4: flags, the slot queue and the action entries
// (implicit destructor). The entries belong here, not to CAIAction: the
// CAIAction constructor's register colouring only matches when both member
// arrays are built by this inlined constructor (the entries loop temporary is
// then created after the queue's).
struct CAIActionRing {
    CAIActionRing() : mFlags(0) {}
    bool testFlag(u16 mask) const { return (mFlags & mask) != 0; }
    // name-guess. Retail numbers the locals of fixed_ring::erase in the opposite order here
    // and in CVision, which calls it directly: here there is one more inline call around it.
    void erase(int index) { queue.erase(index); }

    // name-guess: which of the sets 1..10 of actions is used (AI_ACTION_SET_*, CAIActionEntry::mSet).
    u32 mSet;                 // 0x0
    // 1: the set was just switched; 2 and 4: hold the actions back (clearHoldFlags).
    u16 mFlags;               // 0x4
    CAIActionSlotQueue queue; // 0x8
    CAIActionEntry entries[160]; // 0x218 (CAIAction+0x21C) .. +0xAD8 (160 * 0xE)
};

// CAIAction has the real retail vtable: RTTI, a zero word, then the two
// virtual functions declared below. Keeping the class polymorphic lets MWCC
// emit __vt__Q22cf9CAIAction and its RTTI here; the constructor no longer
// installs a hand-written table pointer.
// size: 0xB1C
class CfObjectActor;

class CAIAction {
public:
    CAIAction();
    ~CAIAction();

    // 0x8: export the trailer slot to outA and the ring entries to outB.
    virtual void saveQueue(CAIActionSlot* outA, CAIActionSlotQueue* outB);
    // 0xC: inverse of 0x8 (import trailer from inA, ring entries from inB).
    virtual void restoreQueue(CAIActionSlot* inA, CAIActionSlotQueue* inB);
    void setOwner(CfObjectActor* owner);

    // AI action evaluation / dispatch (CAIAction.cpp).
    void ringConsume(u32 index);
    int judgeAction(const CAIActionEntry* e, CAIActionSlot* out);
    int tagDispatch(CAIActionSlot* in);
    u32 targetQuery(CAIActionSlot* in);
    u32 queryHandle(CAIActionSlot* q);
    u32 dispatchAct(const CAIActionSlot* cmd);
    void clearTrailer();
    void updateEntriesDelta(f32 delta);
    u32 ringPrepend(const CAIActionSlot* in);
    void ringCompact();
    int ringAppend(const CAIActionSlot* in);
    void storeEntry(int index, int set, int targetFilter, int target, int checkFilter, int checkTarget, int cond1,
                    int condValue1, int cond2, int condValue2, int type, int rate, int flags);
    void clearHoldFlags();
    void resetEntries();
    int fetchAction(CAIActionSlot* out);
    void rebootAction();
    void installEntry(const CAIActionTableEntry* entry);
    // sel picks the table set (0: derive it from the owner's faction); want is
    // the arts id the entry must carry when sel is given explicitly.
    void installArts(u32 sel, u32 want);

    // 0x0: vtable
    CAIActionRing ring; // 0x4 .. 0xADC (slot queue at 0xC, entries at 0x21C)
    CAIActionSlot trailer; // 0xADC .. 0xAFC
    u32 mRequestedSet;        // 0xAFC
    ml::FixStr<16> mArtsName; // 0xB00 name of the installed table entry
    CfObjectActor* mOwner; // 0xB14 owning actor (this CAIAction is its base at +0x3380)
    u32 mOrderTargetId; // 0xB18 name-guess: object the player ordered this actor to attack (CtrlRemote.cpp), 0 = none
};

// Inline in retail (weak copies in CfObjectEne.cpp and wherever else a
// CAIAction owner is destroyed): the body is the inlined destruction of the
// ring member and its slot queue.
inline CAIAction::~CAIAction() {}

} // namespace cf


extern void initAIActionTable(void*);
extern void clearAIActionTable();

// .sbss object at 0x806641B0 - pointer to the AI action config table
// (u16 entry count at +0, variable-length entries at +2). Walked by
// CAIAction::installArts; cleared by clearAIActionTable.
extern cf::CAIActionTable* gAIActionTable;

namespace cf { class CObjectState; struct CBattleStateEntry; }

// Imports used by CAIAction.cpp
#include "kyoshin/cf/CfMapItemManager.hpp" // testActorStatus
int isPcEffectSlotActive(int idx);
#include "kyoshin/cf/CtrlRemoteApi.hpp"
u16 CItem_getNameIdFromFam(u16 value);   // CItem.cpp
#include "kyoshin/plugin/ocBdat.hpp"
// Canonical declarations for the two CBattleState.cpp helpers (CBattleManager and
// CActorParam pass the CBattleState sub-object as an opaque pointer).
bool isBattleStatusKind1(int value);

namespace cf { class CfObject; }
cf::CfObject* firstPcObject();
