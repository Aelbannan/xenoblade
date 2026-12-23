#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

// Thin owner-API header for kyoshin/code_800B06A4 (the cf object-manager
// singleton TU; full owner header include/kyoshin/code_800B06A4.hpp includes
// this one). TUs whose include closure cannot take the full owner header
// include this instead.

namespace cf {
class CfObject;
class CfObjectTbox;
class CfObjectActor;
class CfObjectEne;
class CfObjectMove;
class CfObjectImpl;
struct CfPartyInfo;
}
namespace ml {
struct CVec3;
}
class UnkClass_805764CC;
struct CfSpawnRecord;
cf::CfObject* findObjectById(int id);
// Nonzero when obj is a plausible heap pointer whose work id is still live.
int lookupWorkAtAddr(cf::CfObject* obj);
// Copy a treasure box's TboxInfo into the manager's tbox list.
void copyTboxFromObj(cf::CfObjectTbox* obj);
// Parts-change actor registered for enemy `obj` (0 when none).
cf::CfObjectActor* lookupCA0BySelf(cf::CfObjectEne* obj);
// Spawn a treasure-box actor (mask 0x100) for box `tag` / row `row` at `pos`
// facing `angle`.
cf::CfObjectTbox* spawnVoiceActor(u32 tag, u32 row, const ml::CVec3* pos, float angle);
// Party (B28) / enemy (B48) actor with spawn id `id` (0 when absent).

// Field countdown / reset timers (.sbss / .sdata2 of this unit).
extern float gmFieldCountdown;
extern float sFieldResetFloat;
extern const float gmFieldCountdownStart;

// Sub-manager teardown / reset helpers.
void gmTeardown();
void gmResetSubMgrs();
void gmCallInit1120();
void gmCallNopA();
void gmCallNopB();
bool probeReadyLists();
void setMgrFixStrName(const char* name);
void bindPadSubobjects(u32 enable);
// Manager teardown / release-and-refresh sequence (singleton driven).
void runMgrTeardownSeq();
// Run the per-object item hook over the lists for `itemId`.
void walkListByItemId(u32 itemId, u32 frame);
// Set (on != 0) or clear `mask` in the event-sequence flag word.
// Event-sequence flags (.sbss of code_800B06A4).
extern CFlag32 gEventSequenceFlags;
void gflagSetOrClear(int mask, int on);
// gflagSetOrClear(8, on), forced off while flag bit 6 is set.
void maybeNullThenFlag(int on);
// Destroy and reallocate the tbox pool (reslist at +0xC48).
void rebuildTboxPool();
// Drop the tbox pool entry whose id matches obj (no-op for null).
void removeTboxById(cf::CfObject* obj);
// The parts-change work slot of an enemy's spawn id (field_0x45c0).
cf::CfPartyInfo* lookupCA0By45C0(cf::CfObjectEne* ene);
// Relay sub-B0 slot 0x28 on every party/enemy object of `type` (type >= 0).
void triggerObjsByType(s32 type);
// Walk the manager's reslists for objects of `type`.
void gmWalkByType(u32 type);
// Per-frame object-list tick for the player (flag gates the unk18 rewind path).
void gmDispatchPair(cf::CfObjectMove* player, int flag);

// Object-list heads of the manager's reslists.
cf::CfObject* firstReslistB28();
cf::CfObject* firstReslistB48();
cf::CfObject* firstReslistB68();
cf::CfObject* firstReslistB88();
cf::CfObject* firstReslistBA8();
cf::CfObject* firstReslistBC8();
cf::CfObject* firstReslistBE8();
cf::CfObject* firstReslistC08();
// Object-list successors: each returns the entry after obj in its list
// (the gm list walk is gmInsertObject).
cf::CfObject* gmInsertObject(cf::CfObject* obj);
// Reset the parts-change record of spawn id `id`.
void gmNotifyCA0(u32 id);
// Release a managed object (camera targets, resource refs, list membership).
// Callers hand in CfObject-derived objects through several untyped views.
void gmFileObject(cf::CfObject* obj);
// Event-type gates: nonzero when obj is an actor (CfObjectMove slot 0x200)
// with flag 0x4 set whose CActorParam state word is 4..8.
s32 evtTypeSlot7E(cf::CfObjectMove* obj);
// Retail passes the anchor position and the current range; the gate ignores both.
s32 evtTypeSlot80(cf::CfObjectMove* obj, const ml::CVec3* pos, float range);
// Spawn the object a record's resource token (+0x4) selects; `kind` is
// forwarded to spawnMaskedObject.
cf::CfObject* mapKindToSpawn(const CfSpawnRecord* record, cf::CfObjectImpl* impl);
// Build a scratch record from two resource tokens, then mapKindToSpawn it.
cf::CfObject* spawnFromRecord(u32 resA, u32 resB, cf::CfObjectImpl* impl);
// Script setMono: set or clear the red-mono flag on every enumerated model.
void setMonoFlag(u32 enable);
cf::CfObject* nextReslistB28(cf::CfObject* obj);
cf::CfObject* nextReslistB48(cf::CfObject* obj);
cf::CfObject* nextReslistBE8(cf::CfObject* obj);
cf::CfObject* insertReslistB68(cf::CfObject* obj);
cf::CfObject* insertReslistB88(cf::CfObject* obj);
cf::CfObject* insertReslistBA8(cf::CfObject* obj);
cf::CfObject* insertReslistBC8(cf::CfObject* obj);
cf::CfObject* insertReslistC08(cf::CfObject* obj);
cf::CfObjectActor* findObjB28ById(s32 id);
cf::CfObjectActor* findObjB48ById(s32 id);
