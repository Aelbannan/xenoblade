#pragma once

#include <types.h>

// Thin owner-API header for kyoshin/code_800B06A4 (the cf object-manager
// singleton TU; full owner header include/kyoshin/code_800B06A4.hpp includes
// this one). TUs whose include closure cannot take the full owner header
// include this instead.

namespace cf {
class CfObject;
class CfObjectActor;
}
class UnkClass_805764CC;
cf::CfObject* findObjectById(int id);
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
void teardownGameMgr(UnkClass_805764CC* mgr);
void runMgrTeardownSeq();
// Run the per-object item hook over the lists for `itemId`.
void walkListByItemId(u32 itemId, u32 frame);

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
