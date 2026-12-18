#pragma once

#include <types.h>
#include <string.h>
#include "kyoshin/cf/object/CAIActionSlot.hpp"
#include "kyoshin/code_8025FB10.hpp"

namespace cf {

class CAttackParam;

// 0xC-byte AI action sub-entry (installed via CAIAction::storeEntry).
struct CAIActionSubEntry {
    u8 b0;   // 0x00 -> CAIAction::storeEntry a2
    u8 b1;   // 0x01 (unused)
    u8 b2;   // 0x02 -> a3
    u8 b3;   // 0x03 -> a4
    u8 b4;   // 0x04 -> a6
    u8 b5;   // 0x05 -> a5
    u8 b6;   // 0x06 -> a7
    u8 b7;   // 0x07 -> a8
    u8 b8;   // 0x08 -> a9
    u8 b9;   // 0x09 -> a10
    u8 b10;  // 0x0A -> a11
    u8 b11;  // 0x0B -> a12
};



// Variable-length AI config table entry (stride 0x16 + actionCount * 0xC).
struct CAIActionTableEntry {
    u8 id;                   // 0x00 - selection id
    u8 field_01;             // 0x01
    u16 artsId;              // 0x02 - stored byte-swapped; matched vs owner
                             //        mOwner->unk8C_3 (or 0)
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
    CAIActionRing() : unk4(0) {}
    bool testFlag(u16 mask) const { return (unk4 & mask) != 0; }

    u32 unk0;                 // 0x0 
    u16 unk4;                 // 0x4 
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
    virtual void CAIAction_UnkVirtualFunc1(CAIActionSlot* outA, CAIActionSlotQueue* outB);
    // 0xC: inverse of 0x8 (import trailer from inA, ring entries from inB).
    virtual void CAIAction_UnkVirtualFunc2(CAIActionSlot* inA, CAIActionSlotQueue* inB);
    void CAIAction_setOwner(CfObjectActor* owner);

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
    void storeEntry(int index, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7,
                    int b8, int b9, int b10, int flags);
    void clearRingBits0006();
    void resetEntries();
    int fetchAction(CAIActionSlot* out);
    void rebootAction();
    // sel picks the table set (0: derive it from the owner's faction); want is
    // the arts id the entry must carry when sel is given explicitly.
    void installArts(u32 sel, u32 want);

    // 0x0: vtable
    CAIActionRing ring; // 0x4 .. 0xADC (slot queue at 0xC, entries at 0x21C)
    CAIActionSlot trailer; // 0xADC .. 0xAFC
    u32 unkAFC;        // 0xAFC
    char mArtsName[0x10]; // 0xB00 name of the installed table entry
    u32 mArtsNameLen;  // 0xB10
    CfObjectActor* mOwner; // 0xB14 owning actor (this CAIAction is its base at +0x3380)
    u32 unkB18;        // 0xB18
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
extern void* findObjectById(int);        // C++ linkage -> findObjectById__Fi

namespace cf { class CObjectState; struct CBattleStateEntry; }

// Imports used by CAIAction.cpp
long testActorStatus(void* p, void* out, u32 arg);
extern "C" int canAIUseArts(void* param, void* actor, int flags);
extern "C" void* lookupArtsParamById(void* artsSet, int idx);
int isPcEffectSlotActive(int idx);
u16 getReloadParam0(void);   // canonical u16 form (chapter/episode getter)
#include "kyoshin/cf/CtrlRemoteApi.hpp"
u16 CItem_getNameIdFromFam(u16 value);   // CItem.cpp
extern "C" u32 getBdatStringColumnValue(void* table, const char* col, s32 index = 0); // canonical ocBdat.hpp form; default keeps 2-arg call sites compiling
extern "C" void* CPartsChange_FindActorById(void* table, u32 id);
extern "C" void* CPartsChange_GetActorTable(void);
int isBattleEventKind3(int id);   // canonical int param (CBattleState.cpp definition)
// Canonical declarations for the two CBattleState.cpp helpers (CBattleManager and
// CActorParam pass the CBattleState sub-object as an opaque pointer).
cf::CBattleStateEntry* matchBattleStatusEntry(void* self, u32 id, u32 a, u32 b, u32 c);
bool isBattleStatusKind1(int value);
int ArtsGateClear(void* param, void* actor, int flags);
extern "C" int getArtsSlotByFlatIdx(const void* artsSet, int idx);
extern "C" cf::CAttackParam* getAtkParam(void* artsSet, int idx);
// BDAT select table + global bdat root (data imports).
extern u8 lbl_eu_80501968[];

// CfObjEnumList helper family (retail names unmangled -> extern "C").
namespace cf { class CfObject; }
cf::CfObject* firstReslistB28();
extern "C" cf::CfObject* nextReslistB28(cf::CfObject* obj);
extern "C" void* findObjB28ById(s32);


#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
extern "C" int rand(void);

