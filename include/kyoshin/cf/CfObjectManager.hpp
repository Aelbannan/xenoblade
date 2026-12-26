#pragma once

#include <types.h>
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "kyoshin/util/fixvector.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/util/CFlag.hpp"
#include "monolib/util/FixStr.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "monolib/util/reslist.hpp"

namespace cf {
class CfHikariItemManager;
class CfMapItemManager;
class CfMapMineManager;
class CfObject;
class CfObjectActor;
class CfObjectColl;
class CfObjectEne;
class CfObjectImpl;
class CfObjectMap;
class CfObjectMove;
class CfObjectTbox;
class CfPopManager;
class IFactoryEvent;
struct CfPartyInfo;
}
struct CGimmickGlobal;
struct CfSpawnRecord;
struct SchedResData;

// name-guess: how many treasure boxes there can be.
enum { MAX_TBOX_INFO = 20 };

// name-guess: the manager's objects, sorted by object id.
typedef mtl::fixed_ring<cf::CfObject*, 0x2BE> ObjectRing;

// Object with its weight for the order of loading, smallest first (cmpSortValue).
struct SortEntry {
    cf::CfObject* mPointer; // +0x00
    float mValue;           // +0x04
};

// Objects in range, collected by updateDispRange.
typedef fixvector<SortEntry, 0xE0> ShownObjectList;

// The object manager: creates, lists and removes every cf::CfObject.
// name-guess: class, members and methods named by use, except those the script commands setPopSheet, addPopID, setDispOffArea,
// clearTbox, delAttr and delEventArea call.
class CfObjectManager {
public:
    reslist<cf::CfObject*> mObjList; // 0x00 all objects
    CfObjectManager();
    ~CfObjectManager();
    static CfObjectManager* getInstance();
    // Listeners that are told about created and removed objects.
    void registerFactoryEvent(cf::IFactoryEvent* event);
    void unlinkFactory(cf::IFactoryEvent* event);
    cf::CfObject* createObject(u32 mask,
                    const CfSpawnRecord* payload, cf::CfObjectImpl* impl);
    void loadPopTable();
    void removePopEnemies();
    void setDispOffArea(cf::CfObject* target, int enable, float distance);
    void termManager();
    void removeObject(cf::CfObject* obj);
    void initManager();
    void collectShownObjects(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   ShownObjectList* shown, float dispRange);
    void hideInArea(cf::CfObject* target, reslist<cf::CfObject*>* list, int enable, float limit);
    void ensureFactoryPool();
    void resetManagers();
    void addPopId(u32 id);
    void updatePopEnemies();
    void createMapItems();
    void pickUpMapItems();
    void createGimmicks();
    void updateGimmickGlobal();
    void updateMapMines();
    void advanceObjectSerial();
    void scanMapMines();
    void removeByKind(u32 mask);
    void clearTbox();
    void removeAttrAreas(u32 areaParam);
    void removeEventAreas(const char* name);
    void collectJumpAreas();
    void removeAllObjects();
    void updateDispRange(cf::CfObjectMove* player);
    void updateManagers();
    cf::CfObject* findObject(int id);
    void factoryEventNopA();
    void factoryEventNopB();
    void removeFromLists(cf::CfObject* obj);
    void removeByPopTime(reslist<cf::CfObject*>* list);
    void loadNearestObjects(ShownObjectList* buf);
    void updateObjects(cf::CfObjectMove* player, int skipEnemies);
    u32 addToLists(cf::CfObject* obj);
    s32 updateAreas(cf::CfObjectMove* player);
    void collectAttrAreas(int id);
    bool isFoundArea(cf::CfObject* area); // name-guess: removed by the linker
    void updateDispOffArea();
    void resetObjectSerial();

    ObjectRing mObjectsById; // 0x20 all objects, sorted by id
    reslist<cf::CfObject*> mPcList; // 0xB28 party members
    reslist<cf::CfObject*> mEneList; // 0xB48 enemies
    reslist<cf::CfObject*> mNpcList; // 0xB68 NPCs
    reslist<cf::CfObject*> mObjKindList; // 0xB88 plain objects
    reslist<cf::CfObject*> mMapList; // 0xBA8 maps
    reslist<cf::CfObject*> mAreaList; // 0xBC8 areas
    reslist<cf::CfObject*> mEffectList; // 0xBE8 effects
    reslist<cf::CfObject*> mTboxList; // 0xC08 treasure boxes
    reslist<cf::CfObject*> mFoundAreas; // 0xC28 result of collectJumpAreas and collectAttrAreas
    reslist<cf::TboxInfo> mTboxInfoList; // 0xC48 treasure boxes that come back
    reslist<cf::IFactoryEvent*> mFactoryEvents; // 0xC80 listeners
    cf::CfPopManager* mPopManager; // 0xCA0 enemy groups
    cf::CfMapItemManager* mMapItemManager; // 0xCA4
    cf::CfMapItemManager* mValueItemManager;  // 0xCA8 (a cf::CfValueItemManager)
    cf::CfMapMineManager* mMapMineManager; // 0xCAC
    ml::FixStr<64> mPopSheet; // 0xCB0 script setPopSheet
    u32 mDispOffId; // 0xCF4 object the area is around, 0 for none
    float mDispOffDistance; // 0xCF8
    CGimmickGlobal* mGimmickGlobal; // 0xCFC
    cf::CfHikariItemManager* mHikariItemManager; // 0xD00
    u32 mLowMemoryFrames; // 0xD04 frames without enough memory for the next model
    u32 mObjectSerial; // 0xD08 number of the last object created
    u16 _pad_D0C;       // 0xD0C..0xD0D
    u16 mPopReadyWait; // 0xD0E calls of isPopReady that found everything loaded
    s16 mPurgeTimer; // 0xD10 while it runs no model is loaded
};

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
// Of the present map row: how far enemies are shown, and how far in height they stay.
extern float sCurEneDispR;
extern float sCurEneReleaseH;
extern const float gmShortRangeTime;
inline bool isShortRange() { return gmShortRangeTimer > ml::epsilon; }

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
// The ranges of the present map row.
void loadMapDispRange();
// Create the stored treasure boxes of the area again.
void createAreaTboxes();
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
void releaseResOfEntry(s32 entryNo);
// Remove the attribute areas with this id (script delAttr).
void gmRemoveAttrAreas(u32 areaParam);
// Remove the event areas with this name.
void gmRemoveEventAreas(const char* name);
void gmRemoveAllObjects();
cf::CfObjectColl* gmCreateAttrArea();
cf::CfObjectMap* gmCreateMap(u32 mapId, u32 areaId);
// Every effect lets go of this resource.
void detachEffectResource(SchedResData* resource);
// Update all objects, with `skipEnemies` all but the enemies.
void gmUpdateObjects(cf::CfObjectMove* player, int skipEnemies);

// First object of all, and of the list of each kind.
cf::CfObject* gmFirstObject();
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
bool isHiddenAsUnnamed(cf::CfObjectMove* obj, const ml::CVec3* pos, float range);
// Create the object a spawn record describes.
cf::CfObject* gmCreateObject(const CfSpawnRecord* record, cf::CfObjectImpl* impl);
// Same from two resource tokens.
cf::CfObject* gmCreateObjectFromTokens(u32 modelRes, u32 motionRes, cf::CfObjectImpl* impl);
// Script setMono: red monochrome display of the map and of its objects.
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

// Object lists of the object manager (CfObjectManager.cpp). The entries are the CfObject bases of the objects.
reslist<cf::CfObject*>* getPcObjList();     // +0xB28 party (PC) actors
reslist<cf::CfObject*>* getEneObjList();  // +0xB48 enemy actors
reslist<cf::CfObject*>* getNpcObjList();  // +0xB68
reslist<cf::CfObject*>* getObjKindList();  // +0xB88
reslist<cf::CfObject*>* getAreaObjList();  // +0xBC8
reslist<cf::CfObject*>* getEffectObjList();  // +0xBE8
reslist<cf::CfObject*>* getTboxObjList();  // +0xC08

// Areas found by the last call: map jumps and warp points, or attribute areas with an id.
reslist<cf::CfObject*>* findJumpAreas();
reslist<cf::CfObject*>* findAttrAreas(int id);
