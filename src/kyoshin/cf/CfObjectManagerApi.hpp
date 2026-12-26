#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

// For files that do not need the class CfObjectManager.

namespace cf {
class CfObject;
class CfObjectColl;
class CfObjectMap;
class CfObjectTbox;
class CfObjectActor;
class CfObjectEne;
class CfObjectMove;
class CfObjectImpl;
struct CfPartyInfo;
struct TboxInfo;
}
template <typename T> class reslist;
namespace ml {
struct CVec3;
}
class CfObjectManager;
struct CfSpawnRecord;
struct SchedResData;
CfObjectManager* getInstance();
// The same.
CfObjectManager* getGameMgr();
cf::CfObject* findObjectById(int id);
// Whether the pointer still belongs to a listed object.
bool isLiveObject(cf::CfObject* obj);
// Store the data of a treasure box so that it comes back when the player returns.
void addTboxInfo(cf::CfObjectTbox* obj);
// Leader of the enemy group of `obj` (0 when none).
cf::CfObjectActor* findPartyLeaderOf(cf::CfObjectEne* obj);
// Create a treasure box of rank `tag` with the contents of `row`.
cf::CfObjectTbox* gmCreateTbox(u32 tag, u32 row, const ml::CVec3* pos, float angle);

// Timers of the display range and of the wait for the first enemies.
extern float gmShortRangeTimer;
extern float sPopWaitTime;
extern float sCurEneReleaseH;
extern const float gmShortRangeTime;

// Forwarders to the manager.
void gmTermManager();
void gmResetManagers();
void gmInitManager();
void gmCallNopA();
void gmCallNopB();
bool areObjectsReady();
// Whether every enemy that should be there is loaded.
bool isPopReady();
bool isNearPopReady();
// Range in which enemies are shown.
void setMapDispRange(float range);
void gmSetPopSheet(const char* name);
void gmSetMapItemEnable(u32 enable);
// Load the enemy groups and create items, mines and gimmicks.
void gmStartPop();
// Call CfObjectPc::setupFrame on the party members with this row number.
void setupPcFrame(u32 itemId, u32 frame);
// name-guess: bits of gmManagerFlags.
enum ObjectManagerFlag {
    MANAGER_FLAG_INITIALIZED = 0x1,     // never read
    MANAGER_FLAG_NO_POP = 0x2,          // there are no enemy groups: no sheet, or an event sequence runs
    MANAGER_FLAG_DISP_OFF_AREA = 0x4,   // setDispOffArea hides the objects around a target
    MANAGER_FLAG_ONLY_NAMED = 0x8,      // only named enemies are shown, for want of memory
    MANAGER_FLAG_BATTLE_ENDED = 0x20,   // the enemies fade in at once
    MANAGER_FLAG_EVENT_SEQUENCE = 0x40, // an event sequence runs
    MANAGER_FLAG_SPAWN_AT_ONCE = 0x100 // the next update of the enemy groups goes through all that are near
};
extern CFlag32 gmManagerFlags;
// Shows only named enemies, or all again. Never while an event sequence runs.
void setOnlyNamedShown(int on);
s32 isOnlyNamedShown();
// The stored treasure boxes.
reslist<cf::TboxInfo>* getTboxInfoList();
// Forget all stored treasure boxes.
void clearTboxInfoList();
// Forget the stored data of a treasure box.
void removeTboxInfo(cf::CfObject* obj);
// With 20 or more stored boxes, remove the oldest one.
void removeOldestTbox();
// Data of the group an enemy belongs to.
cf::CfPartyInfo* findPartyInfoOf(cf::CfObjectEne* ene);
// Release the resource with this number from every enemy and NPC.
void releaseResBySerial(s32 type);
// Remove the attribute areas with this id (script delAttr).
void gmRemoveAttrAreas(u32 type);
// Remove the event areas with this name.
void gmRemoveEventAreas(const char* name);
void gmRemoveAllObjects();
cf::CfObjectColl* gmCreateAttrArea();
cf::CfObjectMap* gmCreateMap(u32 first, u32 second);
// Every effect lets go of this resource.
void detachEffectResource(SchedResData* resource);
// Update all objects; `flag` leaves the enemies out.
void gmUpdateObjects(cf::CfObjectMove* player, int skipEnemies);

// First object of the list of each kind.
cf::CfObject* firstPcObject();
cf::CfObject* firstEneObject();
cf::CfObject* firstNpcObject();
cf::CfObject* firstObjKindObject();
cf::CfObject* firstMapObject();
cf::CfObject* firstAreaObject();
cf::CfObject* firstEffectObject();
cf::CfObject* firstTboxObject();
// Object after obj in the list of all objects; the functions for one kind are below.
cf::CfObject* gmNextObject(cf::CfObject* obj);
// Let an enemy group appear (script addPopID).
void gmAddPopId(u32 id);
// Remove an object and every reference to it.
void gmRemoveObject(cf::CfObject* obj);
// Whether obj is an enemy of the named kinds 4 to 8.
bool isNamedEneObject(cf::CfObjectMove* obj);
// Whether obj is hidden because only named enemies are shown. Position and range are not used.
bool isShownOnlyIfNamed(cf::CfObjectMove* obj, const ml::CVec3* pos, float range);
// Create the object a spawn record describes.
cf::CfObject* gmCreateObject(const CfSpawnRecord* record, cf::CfObjectImpl* impl);
// Same from two resource tokens.
cf::CfObject* gmCreateObjectFromTokens(u32 resA, u32 resB, cf::CfObjectImpl* impl);
// Script setMono: red monochrome display of every model.
void gmSetMono(u32 enable);
cf::CfObject* nextPcObject(cf::CfObject* obj);
cf::CfObject* nextEneObject(cf::CfObject* obj);
cf::CfObject* nextEffectObject(cf::CfObject* obj);
cf::CfObject* nextNpcObject(cf::CfObject* obj);
cf::CfObject* nextObjKindObject(cf::CfObject* obj);
cf::CfObject* nextMapObject(cf::CfObject* obj);
cf::CfObject* nextAreaObject(cf::CfObject* obj);
cf::CfObject* nextTboxObject(cf::CfObject* obj);
cf::CfObjectActor* findPcByDataId(s32 id);
cf::CfObjectActor* findEneByDataId(s32 id);
bool isInRangeLowY(f32 range, const ml::CVec3* posA, const ml::CVec3* posB, int isEnemy, int isFar, f32* outDist,
                   u8* outBlocked);
bool isInRangeFullY(f32 range, const ml::CVec3* posA, const ml::CVec3* posB, int isEnemy, int isFar, f32* outDist,
                    u8* outBlocked);
