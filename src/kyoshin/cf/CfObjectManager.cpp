#include <algorithm>
#include <functional>
#include "kyoshin/action/CActParamAnim.hpp"
#include "kyoshin/cf/CActParamAnimGame.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "kyoshin/cf/CfCamBase.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/menu/CMenuArtsSelect.hpp"
#include "kyoshin/cf/CfCamEventManager.hpp"
#include "kyoshin/KyoshinHeap.hpp"
#include <types.h>
#include "kyoshin/ResToken.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/effect/EffectNode.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/cf/CfObjectManager.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <string.h>
#include <math.h>
#include <new>
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"
#include "monolib/math/MathConstants.hpp"
#include "kyoshin/cf/CfObjEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include <kyoshin/cf/CfGameManager.hpp>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include "kyoshin/cf/CfMapMineManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CfGameFlag.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "monolib/scn/ICulling.hpp"

// Frees every node. Unlike clearList it leaves the mPrev of the start node as it is. Only removeAllObjects uses it.
inline void clearReslistLinks(reslist<cf::CfObject*>* list) {
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        _reslist_node<cf::CfObject*>* cur = node;
        node = node->mNext;
        list->freeNode(cur);
    }
    list->mStartNodePtr->mNext = list->mStartNodePtr;
}

// First place whose entry is not below the item, compared by the pointers.
template <int N>
inline u32 ringLowerBound(mtl::fixed_ring<cf::CfObject*, N>* ring, cf::CfObject* const* item) {
    if (ring->mSize == 0) {
        return 0;
    }
    s32 len = ring->mSize;
    u32 lo = 0;
    while (len > 0) {
        s32 half = len / 2;
        u32 mid = lo + half;
        if (std::less<cf::CfObject*>()(ring->mArrayPtr[(ring->mFront + mid) % ring->mCapacity], *item)) {
            lo = mid + 1;
            len -= half + 1;
        } else {
            len = half;
        }
    }
    return lo;
}

// Puts an entry in at its place. The place is found by the pointers, not by the ids the ring is sorted by; the original
// does the same. Whichever side is shorter is moved.
template <int N>
inline void ringInsertSorted(mtl::fixed_ring<cf::CfObject*, N>* ring, cf::CfObject** item_ptr, u8* flagOut) {
    (void)flagOut;
    if (ring->mSize == 0) {
        ring->mArrayPtr[ring->mFront] = *item_ptr;
        ring->mSize += 1;
        return;
    }
    if ((*item_ptr)->getObjectId() >= ring->mArrayPtr[(ring->mFront + ring->mSize - 1) % ring->mCapacity]->getObjectId()) {
        ring->mArrayPtr[(ring->mFront + ring->mSize) % ring->mCapacity] = *item_ptr;
        ring->mSize += 1;
        return;
    }
    u32 lo = ringLowerBound(ring, item_ptr);
    if (lo < ring->mSize / 2) {
        for (s32 i = 0; i < (s32)lo; i++) {
            u32 src = (ring->mFront + i) % ring->mCapacity;
            ring->mArrayPtr[(src - 1) % ring->mCapacity] = ring->mArrayPtr[src];
        }
        ring->mFront = (ring->mFront - 1) % ring->mCapacity;
    } else {
        for (s32 i = ring->mSize - 1; i >= (s32)lo; i--) {
            u32 src = (ring->mFront + i) % ring->mCapacity;
            ring->mArrayPtr[(src + 1) % ring->mCapacity] = ring->mArrayPtr[src];
        }
    }
    ring->mSize++;
    ring->mArrayPtr[(ring->mFront + lo) % ring->mCapacity] = *item_ptr;
}

// Index of the entry equal to *itemPtr, searched from the tail, or -1.
template <int N>
inline s32 findRingEntry(mtl::fixed_ring<cf::CfObject*, N>* ring, cf::CfObject** itemPtr) { // name-guess
    for (s32 i = ring->mSize - 1; i >= 0; i--) {
        if (ring->mArrayPtr[(ring->mFront + i) % ring->mCapacity] == *itemPtr) {
            return i;
        }
    }
    return -1;
}

// Removes the entry at index, shifting whichever side of the ring is shorter over the gap.
template <int N>
inline void ringErase(mtl::fixed_ring<cf::CfObject*, N>* ring, s32 idx) { // name-guess
    ring->mSize--;
    if ((u32)idx < ring->mSize / 2) {
        for (s32 i = idx - 1; i >= 0; i--) {
            u32 src = (ring->mFront + i) % ring->mCapacity;
            ring->mArrayPtr[(src + 1) % ring->mCapacity] = ring->mArrayPtr[src];
        }
        ring->mFront = (ring->mFront + 1) % ring->mCapacity;
    } else {
        for (u32 j = idx; j < ring->mSize; j++) {
            u32 dst = (ring->mFront + j) % ring->mCapacity;
            ring->mArrayPtr[dst] = ring->mArrayPtr[(dst + 1) % ring->mCapacity];
        }
    }
}

// Remove the entry equal to *itemPtr from the sorted ring buffer,
// compacting from whichever side of the removal point is closer.
// Returns the removed index, or -1 when not found.
template <int N>
inline s32 removeRingEntry(mtl::fixed_ring<cf::CfObject*, N>* ring, cf::CfObject** itemPtr) {
    s32 idx = findRingEntry(ring, itemPtr);
    if (idx == -1) {
        return idx;
    }
    ringErase(ring, idx);
    return idx;
}

// Readers and writers of gmManagerFlags. Two of them do the same; retail has both.
inline s32 testManagerFlags(u32 mask) { return gmManagerFlags.test(mask); }
inline u32 isEventSequenceRunning() { return testManagerFlags(MANAGER_FLAG_EVENT_SEQUENCE); }
inline void changeManagerFlags(int mask, int on) {
    if (on != 0) {
        gmManagerFlags.set(mask);
    } else {
        gmManagerFlags.reset(mask);
    }
}
inline void clearManagerFlags(int mask) { gmManagerFlags.reset(mask); }
inline void setManagerFlags(unsigned long flags) { gmManagerFlags.set(flags); }
inline void resetManagerFlags() { gmManagerFlags.clear(); }
inline u32 gmGetWeaponTable() { return (u32)::cf::CfBdat::spItmWpnListFileData; }
inline u16 gmGetMapId() { return gmMapId; }
inline u16 gmGetAreaId() { return gmAreaId; }
inline void dropManagerFlags(int mask) { gmManagerFlags.reset(mask); }
cf::CfObject* nextLiveObject(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void clearFixStrBuf(ml::FixStr<64>* str);
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count);

void removeFromList(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key);
int cmpSortValue(const SortEntry& a, const SortEntry& b);
bool isInDispRange(int lowLimit, float range, const ml::CVec3& posA, const ml::CVec3& posB, int isEnemy, int isFar,
                   float* outDist, u8* outBlocked);
void addToList(reslist<cf::CfObject*>* list, cf::CfObject* obj);

// Display and release radii of the current map row (loadMapDispRange).
float sEneDispR = 90.0f;
float sNpcReleaseR = 50.0f;
float sEneReleaseH = 30.0f;
float sEneReleaseR = 10.0f;
float sCurEneDispR = sEneDispR;
float sCurEneDispRSq = sEneDispR * sEneDispR;
float sCurEneReleaseH = sEneReleaseH;
float sCurNpcReleaseRSq = sNpcReleaseR * sNpcReleaseR;
float gmShortRangeTimer;
float sPopWaitTime;
CFlag32 gmManagerFlags;
u32 sEffectCount; // size of mEffectList, never read. name-guess

// Range in which enemies are shown.
void setMapDispRange(float range) {
    double d = (double)range;
    float sq = (float)d;
    sNpcReleaseR = range;
    sq = sq * sq;
    sCurEneDispR = range;
    sCurEneDispRSq = sq;
    sCurEneReleaseH = sEneReleaseH;
    sCurNpcReleaseRSq = sq;
}

const float gmShortRangeTime = 180.0f;

void loadMapDispRange() {
    BdatHeader* tbl = ::cf::CfBdat::spFldMapListFileData;
    int row = gCurFldMapRow;
    sEneDispR = getBdatStringColumnValue(tbl, "ene_disp_r", row).b;
    sEneReleaseH = getBdatStringColumnValue(tbl, "ene_release_h", row).b;
    sEneReleaseR = getBdatStringColumnValue(tbl, "ene_release_r", row).b;
    sNpcReleaseR = getBdatStringColumnValue(tbl, "npc_release_r", row).b;

    sCurEneDispR = sEneDispR;
    sCurEneDispRSq = sEneDispR * sEneDispR;
    sCurEneReleaseH = sEneReleaseH;
    sCurNpcReleaseRSq = sNpcReleaseR * sNpcReleaseR;
}

inline CfObjectManager* CfObjectManager::getInstance() {
    static CfObjectManager instance;
    return &instance;
}

// The only object manager.
CfObjectManager* getInstance() {
    return CfObjectManager::getInstance();
}

// Inlining is off in four parts of this file: in them the original calls every inline and template function, and
// outside them it inlines the same functions.
#pragma dont_inline on  // noinline-ok: see the comment above

void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count) {
    list->reserve(cf::CfRes::getAllocHandle(), count);
}

CfObjectManager::CfObjectManager()
    : mPopManager(nullptr), mMapItemManager(nullptr), mValueItemManager(nullptr), mMapMineManager(nullptr) {
    mGimmickGlobal = nullptr;
    mHikariItemManager = nullptr;
    mLowMemoryFrames = 0;
    mPopReadyWait = 0;
    mPurgeTimer = 0;
    gmManagerFlags.clear();
}

CfObjectManager::~CfObjectManager() {
}

void CfObjectManager::ensureFactoryPool() {
    if (mFactoryEvents.capacity() == 0) {
        mFactoryEvents.reserve(cf::CfRes::getAllocHandle(), 4);
    }
}

// Allocate the lists and create the managers for items, mines and enemy groups, then tell every registered
// listener.
void CfObjectManager::initManager() {
    allocFactoryPool(&mObjList, 0x2be);
    allocFactoryPool(&mMapList, 2);
    allocFactoryPool(&mPcList, 9);
    allocFactoryPool(&mEneList, 0x60);
    allocFactoryPool(&mNpcList, 0x80);
    allocFactoryPool(&mObjKindList, 0x40);
    allocFactoryPool(&mEffectList, 0x100);
    allocFactoryPool(&mAreaList, 0x80);
    allocFactoryPool(&mTboxList, MAX_TBOX_INFO);
    allocFactoryPool(&mFoundAreas, 0x80);
    mTboxInfoList.reserve(cf::CfRes::getAllocHandle(), MAX_TBOX_INFO);
    mObjectsById.clear();

    mPopManager = new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) cf::CfPopManager;
    mMapItemManager = new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) cf::CfMapItemManager;
    mValueItemManager = new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) cf::CfValueItemManager;
    mGimmickGlobal = new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) CGimmickGlobal;

    mHikariItemManager =
        new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) cf::CfHikariItemManager;

    mMapMineManager =
        new ((mtl::ALLOC_HANDLE)cf::CfRes::getAllocHandle()) cf::CfMapMineManager;

    mPopReadyWait = 0;
    mPurgeTimer = 0;
    mLowMemoryFrames = 0;
    sEffectCount = 0;
    resetObjectSerial();
    cf::CfRes::initPcSlots(-1);
    cf::CfRes::initBattleMotions(-1);
    setManagerFlags(MANAGER_FLAG_INITIALIZED);
    ensureFactoryPool();

    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin();
         it != mFactoryEvents.end(); ++it) {
        (*it)->FactoryEvent3();
    }
}

void factoryListDtor(reslist<cf::CfObject*>* list) { list->destroy(); }

// Undo initManager: delete the managers, remove all objects, free the lists and tell every listener.
void CfObjectManager::termManager() {
    if (mMapMineManager != nullptr) {
        delete mMapMineManager;
        mMapMineManager = nullptr;
    }
    if (mValueItemManager != nullptr) {
        delete mValueItemManager;
        mValueItemManager = nullptr;
    }
    if (mMapItemManager != nullptr) {
        delete mMapItemManager;
        mMapItemManager = nullptr;
    }
    if (mPopManager != nullptr) {
        delete mPopManager;
        mPopManager = nullptr;
    }
    if (mGimmickGlobal != nullptr) {
        delete mGimmickGlobal;
        mGimmickGlobal = nullptr;
    }
    if (mHikariItemManager != nullptr) {
        delete mHikariItemManager;
        mHikariItemManager = nullptr;
    }

    // Take each object out of its lists, end it and clear the entry.
    for (reslist<cf::CfObject*>::iterator outer = mObjList.begin(); outer != mObjList.end(); outer++) {
        if (*outer != nullptr) {
            removeFromLists(*outer);
            if (*outer != nullptr) {
                delete *outer;
                *outer = nullptr;
            }
        }
    }

    factoryListDtor(&mFoundAreas);
    factoryListDtor(&mTboxList);
    factoryListDtor(&mAreaList);
    factoryListDtor(&mEffectList);
    factoryListDtor(&mObjKindList);
    factoryListDtor(&mNpcList);
    factoryListDtor(&mEneList);
    factoryListDtor(&mPcList);
    factoryListDtor(&mMapList);
    factoryListDtor(&mObjList);
    mObjectsById.clear();
    mTboxInfoList.destroy();
    resetManagerFlags();

    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin();
         it != mFactoryEvents.end(); ++it) {
        (*it)->FactoryEvent4();
    }
    mFactoryEvents.destroy();
}

// Remove all objects and clear every list.
void CfObjectManager::removeAllObjects() {
    // First everything but the map.
    removeByKind(0xFFFF & ~cf::CfObject::KIND_MAP);
    removeByKind(-1);
    clearReslistLinks(&mFoundAreas);
    clearReslistLinks(&mTboxList);
    clearReslistLinks(&mAreaList);
    clearReslistLinks(&mEffectList);
    clearReslistLinks(&mObjKindList);
    clearReslistLinks(&mNpcList);
    clearReslistLinks(&mEneList);
    clearReslistLinks(&mPcList);
    clearReslistLinks(&mMapList);
    clearReslistLinks(&mObjList);
    mObjectsById.clear();
    mPopReadyWait = 0;
    mPurgeTimer = 0;
    mLowMemoryFrames = 0;
    sPopWaitTime = 0.0f;
    sEffectCount = 0;
    for (reslist<cf::TboxInfo>::iterator it = mTboxInfoList.begin(); it != mTboxInfoList.end(); it++) {
        (*it).mObjectId = 0;
    }
}

// Remove every treasure box and forget the saved ones (script command clearTbox).
void CfObjectManager::clearTbox() {
    clearTboxInfoList();
    removeByKind(cf::CfObject::KIND_TBOX);
}

// Empty the managers for items, mines, gimmicks and enemy groups.
void CfObjectManager::resetManagers() {
    sPopWaitTime = 0.0f;
    if (mPopManager != nullptr) {
        mPopManager->release();
    }
    if (mMapItemManager != nullptr) {
        mMapItemManager->clearMapItems();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->clearMapItems();
    }
    if (mGimmickGlobal != nullptr) {
        mGimmickGlobal->teardownAll();
    }
    if (mHikariItemManager != nullptr) {
        mHikariItemManager->resetRecords();
    }
    if (mMapMineManager != nullptr) {
        mMapMineManager->ReleasePoints();
    }
}

// Shows only named enemies, or all again. Never while an event sequence runs.
void setOnlyNamedShown(int on) {
    if (isEventSequenceRunning()) {
        on = 0;
    }
    changeManagerFlags(MANAGER_FLAG_ONLY_NAMED, on);
}

s32 isOnlyNamedShown() {
    if (isEventSequenceRunning()) {
        return 0;
    }
    return testManagerFlags(MANAGER_FLAG_ONLY_NAMED);
}

// Turns the map and value item managers' hikari items on or off.
void gmSetMapItemEnable(u32 enable) {
    CfObjectManager* obj = getInstance();
    if (obj->mMapItemManager != nullptr) {
        obj->mMapItemManager->setItemEnable(enable);
    }
    if (obj->mValueItemManager != nullptr) {
        obj->mValueItemManager->setItemEnable(enable);
    }
}

// Once per frame: update the managers for gimmicks, items, mines and enemy groups. During an event only the gimmicks
// go on, and the enemy groups are looked through again after it.
void CfObjectManager::updateManagers() {
    cf::CfObjectMap* map = cf::CfGameManager::getMap();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (CfRes_isInRealtimeEvent()) {
        cf::CfPopManager::requestScan(1);
        cf::CfGameManager::disableGameFlag(GAME_FLAG_MINING);
        mPopReadyWait = 0;
        return;
    }
    if (map == nullptr || player == nullptr || !map->isReady() || !player->isReady()) {
        mPopReadyWait = 0;
        return;
    }
    if (cf::CfGameManager::isSceneStopped()) {
        return;
    }
    if (isPauseFlagSet(PAUSE_FLAG_TIME_SKIP)) {
        return;
    }
    updateGimmickGlobal();
    if (cf::CfGameManager::isEventStarted()) {
        cf::CfPopManager::requestScan(1);
        cf::CfGameManager::disableGameFlag(GAME_FLAG_MINING);
        mPopReadyWait = 0;
        return;
    }
    pickUpMapItems();
    updateMapMines();
    if (testManagerFlags(MANAGER_FLAG_NO_POP) == 0) {
        updatePopEnemies();
    }
}

// Add an enemy group to the list of groups to appear.
void CfObjectManager::addPopId(u32 id){if (mPopManager){mPopManager->addPoint(id);}}

// Choose the sheet with the enemy groups; a null name clears it.
void gmSetPopSheet(const char* name) {
    CfObjectManager* obj = getInstance();
    obj->resetManagers();
    if (name != nullptr) {
        obj->mPopSheet = name;
        clearManagerFlags(MANAGER_FLAG_NO_POP);
        if (strcmp(name, "poptest") == 0) {
            gmStartPop();
        }
    } else {
        clearFixStrBuf(&obj->mPopSheet);
        setManagerFlags(MANAGER_FLAG_NO_POP);
    }
}

// Load the enemy groups of the sheet and create the items, mines and gimmicks of the map.
void gmStartPop() {
    CfObjectManager* obj = getInstance();
    if (testManagerFlags(MANAGER_FLAG_NO_POP) == 0) {
        obj->resetManagers();
        obj->loadPopTable();
    }
    obj->createMapItems();
    obj->scanMapMines();
    obj->createGimmicks();
}

void CfObjectManager::loadPopTable(){if (mPopManager){mPopManager->loadPoints();}}

void CfObjectManager::removePopEnemies(){if (mPopManager){mPopManager->removeAll();}}

// Let the enemy groups that are near appear and the others go.
void CfObjectManager::updatePopEnemies() {
    if (mPopManager == nullptr) return;
    mPopManager->update(sCurEneDispR);
}

// Create the items lying on the map.
void CfObjectManager::createMapItems() {
    if (!cf::CfGameManager::isMapReady()) {
        return;
    }
    if (mMapItemManager != nullptr) {
        mMapItemManager->collectItems();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->collectItems();
    }
}

// Pick up the items lying on the map.
void CfObjectManager::pickUpMapItems() {
    if (mMapItemManager != nullptr) {
        mMapItemManager->tryPickupMapItem();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->tryPickupMapItem();
    }
    if (mHikariItemManager != nullptr) {
        mHikariItemManager->requestAdvance();
    }
}

void CfObjectManager::createGimmicks(){if (mGimmickGlobal){mGimmickGlobal->spawnAll();}}

void CfObjectManager::updateGimmickGlobal(){if (mGimmickGlobal){mGimmickGlobal->updateGlobal();}}

// Set the mines of the map up from its table (see CfMapMineManager::ScanPoints).
void CfObjectManager::scanMapMines() {
    if (cf::CfGameManager::isMapReady() && mMapMineManager) {
        mMapMineManager->ScanPoints();
    }
}

void CfObjectManager::updateMapMines(){if (mMapMineManager){mMapMineManager->UpdateAll();}}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Next serial number for a new object; never zero.
inline void CfObjectManager::advanceObjectSerial() {
    u32 serial = mObjectSerial + 1;
    if ((serial & 0x80000000) || serial == 0) {
        serial = 1;
    }
    mObjectSerial = serial;
}

// Hands the record's model parts to a player or human npc.
static inline void setSpawnParts(cf::CfObject* obj, const CfSpawnRecord* record) {
    obj->setResId(0, record->mMotionRes);
    obj->setResId(1, record->getHeadRes());
    obj->setResId(2, record->mBodyRes);
    obj->setResId(4, record->mWaistRes);
    obj->setResId(3, record->mArmRes);
    obj->setResId(5, record->mLegRes);
    obj->setResId(6, record->mWeaponRes);
    if (record->mLeftMount != 0) {
        obj->setResId(7, record->mWeaponRes);
    }
}

cf::CfObject* CfObjectManager::createObject(u32 mask, const CfSpawnRecord* record,
                                                   cf::CfObjectImpl* impl) {
    const char* name;
    cf::CfObject* obj = nullptr;
    ResInfoTable* res = cf::CfRes::getTable();
    u16 kind = mask;
    u32 modelRes = 0;
    u32 motionRes = 0;
    if (record != nullptr) {
        motionRes = record->mMotionRes;
        modelRes = record->getHeadRes();
    }

    switch (kind) {
    case cf::CfObject::KIND_MAP:
        obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectMap();
        if (obj != nullptr) {
            obj->mResToken = modelRes;
            obj->mObjectId = mObjectSerial;
            advanceObjectSerial();
        }
        break;

    case cf::CfObject::KIND_PC: {
        ResInfoEntry* effectEntry;
        if (res != nullptr) {
            if (record->mIsNpc != 0) {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectNpc(1);
            } else {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectPc();
            }
        }
        u32 pcId = Tok_GetParam1(modelRes);
        if (obj == nullptr) break;

        // Fiora leaves before step 42 of the story and comes back as a Mechon there; outside that they get no slot.
        int slot = -1;
        bool needSlot = true;
        if (pcId == cf::CHARA_FIORA && cf::CfGameManager::getStoryProgress() >= 42) {
            needSlot = false;
        } else if (pcId == cf::CHARA_FIORA_MECHON && cf::CfGameManager::getStoryProgress() < 42) {
            needSlot = false;
        } else {
            slot = cf::CfRes::acquirePcSlot(pcId, 1, 0);
            if (slot < 0) {
                cfResNopValueSink(0);
            }
        }

        int entryNo = -1;    // see getPcEntryIndex
        int sharedSlot = -1; // of the battle motions
        int wasLoaded = 0;
        if (res != nullptr && slot >= 0 && record->mIsNpc == 0) {
            wasLoaded = cf::CfRes::hasBattleMotion(motionRes);
            sharedSlot = cf::CfRes::acquireBattleMotion(motionRes);
            if (sharedSlot >= 0) {
                entryNo = cf::CfRes::getTable()->getPcEntryIndex(slot);
            }
            if (sharedSlot < 0) {
                slot = -1;
            }
        }

        if (slot >= 0) {
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            move->setResEntryNo(entryNo);
            move->setResEntryIndex(slot);
            move->setSharedSlot(sharedSlot);
            setSpawnParts(move, record);
            move->mObjectId = mObjectSerial;
            move->mWeaponMounts[0] = record->mRightMount;
            move->mWeaponMounts[1] = record->mLeftMount;
            move->mWeaponIds[0] = record->mRightWeapon;
            move->mWeaponIds[1] = record->mLeftWeapon;
            if (sharedSlot >= 0) {
                ResInfoEntry* motionEntry = cf::CfRes::tryGetPcMotionEntry(slot);
                ResInfoEntry* weaponMotionEntry = cf::CfRes::tryGetPcWeaponMotionEntry(slot);
                ResInfoEntry* battleMotionEntry = cf::CfRes::tryGetPcBattleMotionEntry(slot);
                ResInfoEntry* soundEntry = cf::CfRes::tryGetPcSoundEntry(slot);
                effectEntry = cf::CfRes::tryGetPcEffectEntry(slot);
                motionEntry->mSharedSlot = sharedSlot;
                weaponMotionEntry->mSharedSlot = sharedSlot;
                battleMotionEntry->mSharedSlot = sharedSlot;
                soundEntry->mSharedSlot = sharedSlot;
                effectEntry->mSharedSlot = sharedSlot;
                mask = cf::CfObject::KIND_PC;
                if (!wasLoaded) {
                    effectEntry->releaseEffectData(true);
                    motionEntry->mResId = 0;
                    weaponMotionEntry->mResId = 0;
                    battleMotionEntry->mResId = 0;
                    effectEntry->mResId = 0;
                    soundEntry->mResId = 0;
                    // Take the shared slot away from every other member.
                    for (int i = 0; i < 7; i++) {
                        if (i == slot) continue;
                        ResInfoEntry* otherMotion = cf::CfRes::tryGetPcMotionEntry(i);
                        if (otherMotion->mSharedSlot != sharedSlot) continue;
                        ResInfoEntry* otherWeaponMotion = cf::CfRes::tryGetPcWeaponMotionEntry(i);
                        ResInfoEntry* otherBattleMotion = cf::CfRes::tryGetPcBattleMotionEntry(i);
                        ResInfoEntry* otherSound = cf::CfRes::tryGetPcSoundEntry(i);
                        ResInfoEntry* otherEffect = cf::CfRes::tryGetPcEffectEntry(i);
                        otherEffect->releaseEffectData(true);
                        otherMotion->mResId = 0;
                        otherWeaponMotion->mResId = 0;
                        otherBattleMotion->mResId = 0;
                        otherEffect->mResId = 0;
                        otherSound->mResId = 0;
                        otherMotion->mSharedSlot = 0;
                        otherWeaponMotion->mSharedSlot = 0;
                        otherBattleMotion->mSharedSlot = 0;
                        otherSound->mSharedSlot = 0;
                        otherEffect->mSharedSlot = 0;
                    }
                }
            } else {
                mask = cf::CfObject::KIND_HUMAN_NPC | cf::CfObject::KIND_NPC;
            }
            advanceObjectSerial();
        } else if (needSlot) {
            if (obj != nullptr) {
                delete obj;
                obj = nullptr;
            }
        } else {
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            move->setResEntryNo(entryNo);
            move->setResEntryIndex(slot);
            move->setSharedSlot(sharedSlot);
            setSpawnParts(move, record);
            move->mObjectId = mObjectSerial;
            mask = cf::CfObject::KIND_HUMAN_NPC | cf::CfObject::KIND_NPC;
            advanceObjectSerial();
        }
        break;
    }

    case cf::CfObject::KIND_ENE:
    case cf::CfObject::KIND_NPC:
        if (res != nullptr) {
            if (kind == cf::CfObject::KIND_ENE) {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectEne();
            } else {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectNpc(0);
            }
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            if (move != nullptr) {
                move->setResEntryNo(0);
                move->setResEntryIndex(-1);
                move->setResId(0, motionRes);
                move->setResId(1, modelRes);
                move->mObjectId = mObjectSerial;
                advanceObjectSerial();
            }
        }
        break;

    case cf::CfObject::KIND_OBJ:
        if (res != nullptr) {
            cf::CfObjectObj* object = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectObj();
            obj = object;
            if (object != nullptr) {
                object->setup(modelRes, motionRes);
                object->mObjectId = mObjectSerial;
                advanceObjectSerial();
            }
        }
        break;

    case cf::CfObject::KIND_TBOX:
        if (res != nullptr) {
            cf::CfObjectTbox* tbox = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectTbox();
            obj = tbox;
            if (tbox != nullptr) {
                tbox->setup(modelRes, motionRes);
                tbox->mObjectId = mObjectSerial;
                advanceObjectSerial();
            }
        }
        break;

    case cf::CfObject::KIND_EFFECT:
        if (res != nullptr) {
            if (mEffectList.size() < mEffectList.capacity()) {
                obj = new ((unsigned long)cf::CfRes::getAllocHandle()) cf::CfObjectEff();
            }
            cf::CfObjectEff* effect = static_cast<cf::CfObjectEff*>(obj);
            if (effect != nullptr) {
                name = "";
                effect->mObjectNameLen = strlen(name);
                strcpy(effect->mObjectName, name);
                effect->mDataIndex = Tok_GetParam3(motionRes);
                effect->mResToken = modelRes;
                effect->mObjectId = mObjectSerial;
                advanceObjectSerial();
            }
        }
        break;

    case cf::CfObject::KIND_ATTR:
        if (res != nullptr) {
            cf::CfObjectColl* coll = new (cf::CfRes::getAllocHandle()) cf::CfObjectColl();
            obj = coll;
            if (coll != nullptr) {
                coll->mObjectId = mObjectSerial;
                advanceObjectSerial();
                coll->setVisible(1);
            }
        }
        break;

    case cf::CfObject::KIND_POINT:
        if (res != nullptr) {
            cf::CfObjectPoint* point = new (cf::CfRes::getAllocHandle()) cf::CfObjectPoint();
            obj = point;
            if (point != nullptr) {
                point->mObjectId = mObjectSerial;
                advanceObjectSerial();
                point->setVisible(1);
            }
        }
        break;
    }

    if (gmGameFlags & GAME_FLAG_EVENT_STARTED) {
        mask |= cf::CfObject::KIND_EVENT;
    }
    if (obj != nullptr) {
        obj->mKindFlags = mask;
        obj->mResToken = modelRes;
        addToLists(obj);
        obj->initialize(impl);
        for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin(); it != mFactoryEvents.end(); ++it) {
            (*it)->FactoryEvent1(obj);
        }
    }
    return obj;
}

#pragma dont_inline on  // noinline-ok: see allocFactoryPool

void addToList(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    list->push_back(obj);
}

// File a new object into the list of its kind and into the ring sorted by object id.
u32 CfObjectManager::addToLists(cf::CfObject* obj) {
    if (obj->isMapKind()) {
        mObjList.push_front(obj);
    } else if (obj->isPcKind()) {
        // The map stands first in the list, the party behind it.
        reslist<cf::CfObject*>::iterator afterMap(nullptr);
        reslist<cf::CfObject*>::iterator afterPc(nullptr);
        for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
            cf::CfObject* other = *it++;
            if (other->isMapKind()) {
                afterMap = it;
            } else if (other->isPcKind()) {
                afterPc = it;
            } else {
                break;
            }
        }
        if (afterPc != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(afterPc, obj);
        } else if (afterMap != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(afterMap, obj);
        } else {
            addToList(&mObjList, obj);
        }
    } else {
        addToList(&mObjList, obj);
    }

    u8 flag = 0;
    ringInsertSorted(&mObjectsById, &obj, &flag);
    if (obj->isPcKind()) {
        addToList(&mPcList, obj);
    } else if (obj->isTboxKind()) {
        addToList(&mTboxList, obj);
    } else if (obj->isEneKind()) {
        addToList(&mEneList, obj);
    } else if (obj->isNpcKind()) {
        addToList(&mNpcList, obj);
    } else if (obj->isObjKind()) {
        addToList(&mObjKindList, obj);
    } else if (obj->isEffectKind() || obj->testKindBit6()) {
        addToList(&mEffectList, obj);
    } else if (obj->isAttrKind() || obj->isPointKind()) {
        addToList(&mAreaList, obj);
    } else if (obj->isMapKind()) {
        addToList(&mMapList, obj);
    }
    return 1;
}

// Drop every entry holding obj from a CfObject* pool list.
void removeFromList(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    unlinkNodesByKey(list, obj);
}

// Remove an object: clear every reference the managers hold, tell the listeners and take it out of its lists.
void CfObjectManager::removeObject(cf::CfObject* obj) {
    if (obj == nullptr) {
        return;
    }
    if (cf::CfGameManager::getCamera() != nullptr &&
        cf::CfGameManager::getCamera()->getTarget() == obj) {
        cf::CfGameManager::getCamera()->setTarget(nullptr);
    }
    CfCamEventManager* camMgr = CfCamEventManager::getInstance();
    if (camMgr != nullptr) {
        for (int i = 0; i < 3; i++) {
            cf::CfCam* slot = camMgr->getSlot(i);
            if (slot != nullptr && slot->getTarget() == obj) {
                slot->setTarget(nullptr);
            }
        }
    }
    if (obj->isPcKind()) {
        s16 id = static_cast<cf::CfObjectMove*>(obj)->getSharedSlot();
        cf::CfRes::releasePcSlot(obj->getDataIndex());
        if (id >= 0) {
            cf::CfRes::releaseBattleMotion(id);
        }
    } else if (obj->isHumanNpc()) {
        cf::CfRes::releasePcSlot(obj->getDataIndex());
    } else if (obj->isEneKind()) {
        cf::CfObjectEne* enemy = static_cast<cf::CfObjectEne*>(obj);
        bool defeated = enemy->isDead() || enemy->isMarkedDefeated();
        if (!defeated) {
            cf::CfPopManager::removeEnemy(enemy, 1);
        } else {
            if (enemy->getSoundRecord() >= 0) {
                cf::CfSoundMan::stopObjectSounds(enemy->getSoundRecord(), enemy->getObjectId(), 10);
            }
            cf::CfPartyInfo* party = findPartyInfoOf(enemy);
            if (party != nullptr && party->findMemberId(enemy->getObjectId()) >= 0) {
                cf::CfPopManager::defeatEnemy(enemy, 0, 0);
            }
        }
    }
    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin();
         it != mFactoryEvents.end(); ++it) {
        (*it)->FactoryEvent2(obj);
    }
    removeFromList(&mObjList, obj);
    removeFromLists(obj);
    removeRingEntry(&mObjectsById, &obj);
    if (obj != nullptr) {
        delete obj;
    }
}

// Take an object out of the list of its kind.
void CfObjectManager::removeFromLists(cf::CfObject* obj) {
    if (obj == nullptr) {
        return;
    }
    if (obj->isPcKind()) {
        removeFromList(&mPcList, obj);
    } else if (obj->isTboxKind()) {
        removeFromList(&mTboxList, obj);
    } else if (obj->isEneKind()) {
        removeFromList(&mEneList, obj);
    } else if (obj->isNpcKind()) {
        removeFromList(&mNpcList, obj);
    } else if (obj->isObjKind()) {
        removeFromList(&mObjKindList, obj);
    } else if (obj->isEffectKind() || obj->testKindBit6()) {
        removeFromList(&mEffectList, obj);
    } else if (obj->isAttrKind() || obj->isPointKind()) {
        removeFromList(&mAreaList, obj);
    } else if (obj->isMapKind()) {
        removeFromList(&mMapList, obj);
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Remove every object of the kinds in the mask.
void CfObjectManager::removeByKind(u32 mask) {
    for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
        cf::CfObject* data = *it;
        ++it;
        if (mask & data->mKindFlags) {
            removeObject(data);
        }
    }
}

// Remove the attribute areas with this parameter.
void CfObjectManager::removeAttrAreas(u32 areaParam) {
    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;
        if (data->mAreaType == cf::CfObjectColl::AREA_ATTR && (s32)areaParam == (s32)(u16)data->mAreaParam) {
            removeObject(data);
        }
    }
}

// Remove the event areas with this name, or all of them for a null name.
void CfObjectManager::removeEventAreas(const char* name) {
    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;

        if (data->mAreaType == cf::CfObjectColl::AREA_EVENT) {
            if (name == nullptr || strcmp(data->mNames[0].c_str(), name) == 0) {
                removeObject(data);
            }
        }
    }
}

// Collect the map jumps and warp points in mFoundAreas.
void CfObjectManager::collectJumpAreas() {
    mFoundAreas.clear();

    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end(); ++it) {
        cf::CfObject* data = *it;
        s32 type = static_cast<cf::CfObjectColl*>(data)->mAreaType;
        if (type == cf::CfObjectColl::AREA_MAP_JUMP || type == cf::CfObjectColl::AREA_WARP) {
            addToList(&mFoundAreas, data);
        }
    }
}

// Collect the attribute areas with this parameter in mFoundAreas.
void CfObjectManager::collectAttrAreas(int id) {
    mFoundAreas.clear();

    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end(); ++it) {
        cf::CfObject* data = *it;
        cf::CfObjectColl* area = static_cast<cf::CfObjectColl*>(data);
        if (area->mAreaType == cf::CfObjectColl::AREA_ATTR && id == (u16)area->mAreaParam) {
            addToList(&mFoundAreas, data);
        }
    }
}

// The linker removed this function from the game; its body and its name are a guess. Evidence: std::find over a list of
// objects comes out at this place, between two members, so a function here called it before nextLiveObject does.
// Whether the last collectJumpAreas or collectAttrAreas found this area.
bool CfObjectManager::isFoundArea(cf::CfObject* area) {
    return mFoundAreas.find(area) != mFoundAreas.end();
}

void CfObjectManager::resetObjectSerial() {
    mObjectSerial = 0x10000;
}

// Whether every object of the list that was made for the event has finished loading. name-guess
static bool areEventObjectsReady(reslist<cf::CfObject*>* list) {
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if ((*it)->isEventObject() && !(*it)->isReady()) {
            return false;
        }
    }
    return true;
}

// Whether all actors and effects that were made for the event have finished loading.
bool areObjectsReady() {
    CfObjectManager::getInstance();
    if (!areEventObjectsReady(getPcObjList())) {
        return false;
    }
    if (!areEventObjectsReady(getEneObjList())) {
        return false;
    }
    if (!areEventObjectsReady(getNpcObjList())) {
        return false;
    }
    if (!areEventObjectsReady(getEffectObjList())) {
        return false;
    }
    return true;
}

// name-guess: only an inlined copy is left.
static bool isLineBlocked(ICulling* culling, const ml::CVec3& start, const ml::CVec3& end, int isEnemy) {
    int mode = 2;
    if (isEnemy != 0) {
        mode = 1;
    }
    return culling->isRayOccluded(start, end, mode);
}

// Whether posB is within `range` of posA horizontally and within the vertical limit, which is lower with lowLimit.
// Objects seen from far have three times the range. The range shrinks when scenery blocks the line between the two
// points; *outDist gets the horizontal distance and *outBlocked whether the line is blocked.
bool isInDispRange(int lowLimit, float range, const ml::CVec3& posA, const ml::CVec3& posB, int isEnemy, int isFar,
                   float* outDist, u8* outBlocked) {
    ml::CVec3 delta;
    delta = posB;
    nw4r::math::VEC3Sub(delta, delta, posA);
    if (isFar != 0) {
        range *= 3.0f;
    }
    // Horizontal distance only (x/z).
    *outDist = nw4r::math::FSqrt(delta.x * delta.x + delta.z * delta.z);
    float height = ml::math::abs(delta.y);
    float heightLimit = sCurEneReleaseH;
    if (lowLimit != 0) {
        heightLimit *= 0.75f;
    }
    if (*outDist >= range || height >= heightLimit) {
        return false;
    }
    // The line runs one unit above both points.
    u32 blocked = 0;
    CScn* scene = gmScene;
    if (scene->mCulling != nullptr) {
        blocked = isLineBlocked(scene->mCulling, posB + ml::CVec3(0.0f, 1.0f, 0.0f),
                            posA + ml::CVec3(0.0f, 1.0f, 0.0f), isEnemy);
    }
    if (outBlocked != nullptr) {
        *outBlocked = blocked;
    }
    float rate = isEnemy != 0 ? 0.5f : 0.4f;
    return *outDist < range * (blocked != 0 ? rate : 1.0f);
}

// Whether the object is an actor of the named kinds 4 to 8.
bool isNamedEneObject(cf::CfObjectMove* obj) {
    bool result = false;
    if (obj != nullptr) {
        if (obj->isActor() && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(obj);
            if (actor->isNamed4to8()) {
                result = true;
            }
        }
    }
    return result;
}

bool isNamedEne(cf::CfObjectEne* ene) {
    return ene->isNamed4to8();
}

bool isNamedKind(cf::CfObjectEne* ene, u32 named) { return ene->mNamed == named; }

// Whether the object is hidden because only named enemies are shown at the moment. The position and the range are
// not used.
bool isHiddenAsUnnamed(cf::CfObjectMove* obj, const ml::CVec3* pos, float range) {
    if (gmManagerFlags.test(MANAGER_FLAG_EVENT_SEQUENCE)) {
        return false;
    }
    s32 isNamed;
    bool hidden = false;
    isNamed = 0;
    if (obj != nullptr) {
        if (obj->isActor() && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            cf::CfObjectActor* actor = static_cast<cf::CfObjectActor*>(obj);
            if (actor->isNamed4to8()) {
                isNamed = 1;
            }
        }
    }
    if (isNamed == 0 && isOnlyNamedShown() != 0) {
        hidden = true;
    }
    return hidden;
}

// Kills an enemy of the current battle that is falling: sets its HP to 0 and returns 1. name-guess
s32 killFallenEnemy(cf::CfObjectEne* obj) {
    s32 defeated;
    cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
    defeated = 0;
    if (obj->isDead() || (obj->mLoadFlags & cf::CfObject::LOAD_DEFEATED) != 0) {
        defeated = 1;
    }
    if (defeated == 0) {
        if ((obj->mKindFlags & cf::CfObject::KIND_AIRBORNE) == 0) {
            if (mgr != nullptr) {
                if (mgr->isBattleMember(obj)) {
                    cf::CActParamAnimGame* anim = obj->mTarget[0];
                    s32 falling = 0;
                    if (anim != nullptr) {
                        falling = (anim->mMoveFlags >> 18) & 1; // MOVE_FALLING_DEEP
                    }
                    if (falling != 0) {
                        obj->setHp(0.0f);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

#pragma dont_inline on  // noinline-ok: see allocFactoryPool

// name-guess: the size budget of loadNearestObjects, in the units of getSizeUnits.
enum { MAX_SIZE_UNITS = 8 };

// Sort the collected objects by weight and load the nearest ones until the size budget is used; the others are
// unloaded. Nothing is loaded while mPurgeTimer runs.
void CfObjectManager::loadNearestObjects(ShownObjectList* buf) {
    std::sort(buf->begin(), buf->end(), cmpSortValue);
    isPauseFlagSet(PAUSE_FLAG_WAIT_POP);
    isPauseFlagSet(PAUSE_FLAG_LOW_MEMORY);
    if (getGimmickGlobal() != nullptr) {
        getGimmickGlobal()->isLockActive();
    }
    isPauseFlagSet(PAUSE_FLAG_WAIT_NEAR_POP);
    bool purging = mPurgeTimer != 0;
    bool firstOnly = isOnlyNamedShown() != 0 && cf::CfPopManager::getLoadState() >= 4;
    u32 sizeUnits = 0;
    fixvector<u32, 0xE0> tokens;
    KyoshinHeap::getMaxFreeRes();
    SortEntry* cur = buf->begin();
    while (cur != buf->end()) {
        cf::CfObject* obj = cur->mPointer;
        if (obj->testFlags(cf::CfObject::OBJ_VISIBLE)) {
            if (purging != 0 || sizeUnits >= MAX_SIZE_UNITS) {
                if (obj->testLoadFlags(cf::CfObject::LOAD_REQUEST)) {
                    obj->requestUnload();
                }
            } else {
                if (!obj->testLoadFlags(cf::CfObject::LOAD_REQUEST)) {
                    obj->requestLoad();
                }
            }
            if (sizeUnits == 0 && firstOnly != 0) {
                sizeUnits = MAX_SIZE_UNITS;
            }
            u32 token = obj->getResToken();
            if (token != 0) {
                u32 found = 0;
                for (u32 i = 0; i < tokens.size(); i++) {
                    if (tokens[i] == token) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    tokens.push_back(token);
                    sizeUnits += static_cast<cf::CfObjectMove*>(obj)->getSizeUnits();
                }
            }
        }
        cur++;
    }
}

// Collects the objects of the list that are in range in `shown`, each with its weight: near ones first, named
// enemies before others. The range is shorter while something waits for the enemies or a gimmick is locked. Models fade
// over the last two metres of the range; enemies out of range are removed, others unloaded.
void CfObjectManager::collectShownObjects(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   ShownObjectList* shown, float dispRange) {
    if (list->empty()) {
        return;
    }

    ml::CVec3 basePos;
    if (anchor != nullptr) {
        basePos = *anchor->getPosVector();
    }

    float baseRange = dispRange + sEneReleaseR;
    float curRange = baseRange;
    cf::CfGameManager::isInBattle();

    int battleEnded = testManagerFlags(MANAGER_FLAG_BATTLE_ENDED);
    int realtimeEvent = cf::CfGameManager::testGameFlags(GAME_FLAG_REALTIME_EVENT) != 0;
    dropManagerFlags(MANAGER_FLAG_BATTLE_ENDED);
    int waitPop = isPauseFlagSet(PAUSE_FLAG_WAIT_POP) != 0;
    int lowMemory = isPauseFlagSet(PAUSE_FLAG_LOW_MEMORY) != 0;
    int lockActive = getGimmickGlobal() != nullptr ? getGimmickGlobal()->isLockActive() : 0;
    bool shortRange = isShortRange();
    int waitNearPop = isPauseFlagSet(PAUSE_FLAG_WAIT_NEAR_POP) != 0;
    bool eventRunning = cf::CfGameManager::isEventRunning();

    // When there has been no room for more than four frames, the files that are not in use are dropped for up to
    // ten frames.
    if ((waitPop && lowMemory) || (waitNearPop && isOnlyNamedShown() != 0)) {
        mLowMemoryFrames++;
        if (mLowMemoryFrames > 4 && mPurgeTimer == 0) {
            mPurgeTimer = 10;
        }
    } else {
        mLowMemoryFrames = 0;
    }
    if (mPurgeTimer > 0) {
        mPurgeTimer--;
        if (KyoshinHeap::getMaxFreeRes() >= 0x5e8000u) {
            mPurgeTimer = 0;
        } else if (mPurgeTimer >= 8) {
            bool waitsInEvent = false;
            if (cf::CfGameManager::isEventRunning() &&
                isPauseFlagSet(PAUSE_FLAG_WAIT_POP | PAUSE_FLAG_WAIT_NEAR_POP)) {
                waitsInEvent = true;
            }
            cf::CfRes::tryFreeFieldFiles(waitsInEvent);
        } else {
            cf::CfRes::tryFreeAllSoon();
        }
    }

    if (waitPop && lowMemory) {
        curRange = 10.0f;
    } else if (shortRange) {
        curRange = 30.0f;
    } else if (lockActive != 0) {
        curRange *= 0.5f;
    } else if (waitPop) {
        curRange *= 0.5f;
    } else if (waitNearPop && lowMemory) {
        curRange = 30.0f;
    } else if (waitNearPop) {
        curRange *= 0.5f;
    }

    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end();) {
        bool hidden;
        cf::CfObjectMove* obj = static_cast<cf::CfObjectMove*>(*it);
        it++;
        if (obj->isRemoveRequested()) {
            continue;
        }
        float range = curRange;
        float fadeRange = curRange;
        bool isFar = false;
        bool anyDistance = false;
        bool sameHeight = false;
        hidden = false;

        if (obj->isNpcKind() && obj->getAppearAlpha() == 0.0f) {
            hidden = true;
        }
        if (obj->isEneKind()) {
            int eneType = static_cast<cf::CfObjectEne*>(obj)->getPopColumn("ene_type").b;
            if (!waitPop) {
                fadeRange = range;
                if ((eneType & CfPopPoint::ENE_FAR) != 0 && !waitPop) {
                    fadeRange *= 3.0f;
                    isFar = true;
                    range = fadeRange;
                }
            }
            if ((eneType & CfPopPoint::ENE_ANY_DISTANCE) != 0) {
                anyDistance = true;
            }
            if ((eneType & CfPopPoint::ENE_SAME_HEIGHT) != 0) {
                sameHeight = true;
            }
        }
        if (obj->testObjectFlags(8) != 0 || obj->isEventObject()) {
            obj->requestLoad();
            continue;
        }
        if (realtimeEvent) {
            if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                obj->requestUnload();
            }
            continue;
        }
        if (anchor == nullptr) {
            continue;
        }

        bool special = anyDistance || sameHeight;
        float testRange = special ? baseRange : curRange;
        float dist;
        bool inRange = isInDispRange(0, testRange, basePos, *obj->getPosVector(),
                                           obj->isEneKind(), isFar, &dist, nullptr);
        if (anyDistance) {
            inRange = true;
        } else if (sameHeight) {
            float limit = sCurEneReleaseH;
            inRange = ml::math::abs(basePos.y - obj->getPosVector()->y) < limit;
        }
        if (hidden) {
            inRange = false;
        }

        if (inRange) {
            if (!obj->testFlags(cf::CfObject::OBJ_VISIBLE)) {
                if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                    obj->requestUnload();
                }
            } else if (isHiddenAsUnnamed(obj, &basePos, range)) {
                obj->requestUnload();
            } else {
                if (!obj->testLoadFlags(cf::CfObject::LOAD_REQUEST) && (anyDistance || sameHeight)) {
                    obj->requestLoad();
                }
                SortEntry entry;
                entry.mPointer = obj;
                if (anyDistance || sameHeight) {
                    entry.mValue = 0.1f;
                } else if (isFar) {
                    entry.mValue =
                        (dist + ml::math::abs(obj->getPosVector()->y - basePos.y)) / 3.0f;
                } else {
                    entry.mValue =
                        dist + 4.0f * ml::math::abs(obj->getPosVector()->y - basePos.y);
                }
                cf::CfObjectActor* actor = getObjectActor(obj);
                if (actor != nullptr && isNamedEne(static_cast<cf::CfObjectEne*>(actor))) {
                    entry.mValue *= 0.6f;
                    if (actor->getSizeUnits() != 0) {
                        if (actor->getSizeUnits() >= 5 &&
                            isNamedKind(static_cast<cf::CfObjectEne*>(actor), 5)) {
                            entry.mValue /= 10.0f;
                        } else {
                            entry.mValue /= actor->getSizeUnits();
                        }
                    }
                }
                shown->push_back(entry);
            }

            // Fade the model out over the last two metres of its range.
            if (obj->testObjectFlags(cf::CfObject::OBJ_FADE_IN | cf::CfObject::OBJ_FADE_OUT) == 0 &&
                obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0 &&
                !cf::CfGameManager::testGameFlags(GAME_MASK_TALK)) {
                float remaining = fadeRange - dist;
                if (battleEnded != 0 && obj->isEneKind() && obj->isReady()) {
                    obj->fadeIn(20.0f);
                } else if (anyDistance || sameHeight) {
                    if (obj->isEneKind() && obj->getTransparency() > 0.0f) {
                        obj->fadeIn(20.0f);
                    }
                    if (obj->getSubModel() != nullptr) {
                        obj->getSubModel()->setHideWhenCulled(0);
                    }
                } else if (remaining <= 2.0f) {
                    float blend = 0.5f * (2.0f - remaining);
                    if (blend < 0.0f) {
                        blend = 0.0f;
                    } else if (blend > 1.0f) {
                        blend = 1.0f;
                    }
                    obj->setRangeAlpha(1.0f - blend);
                } else if (remaining > 2.0f) {
                    obj->setRangeAlpha(1.0f);
                }
            }
        } else if (!obj->testFlags(0x08000000) && obj->isEneKind() && !inRange) {
            cf::CfObjectEne* enemy = static_cast<cf::CfObjectEne*>(obj);
            int skip = 0;
            if (enemy->isDead() || enemy->isMarkedDefeated()) {
                skip = 1;
            }
            if (skip != 0) {
                continue;
            }
            if (waitPop && lowMemory && isNamedEne(enemy)) {
                if (!obj->testLoadFlags(cf::CfObject::LOAD_UNLOAD)) {
                    if (obj->testLoadFlags(cf::CfObject::LOAD_MADE_ROOM)) {
                        obj->requestLoad();
                    } else {
                        obj->requestUnload();
                        obj->addLoadFlags(cf::CfObject::LOAD_MADE_ROOM);
                    }
                }
                continue;
            }
            skip = killFallenEnemy(enemy);
            if (skip != 0) {
                continue;
            }
            if (enemy->getPopSerial() != 0) {
                if (enemy->isPartyLeader()) {
                    removeObject(enemy);
                } else if (findPartyLeaderOf(enemy) == nullptr) {
                    removeObject(enemy);
                }
            } else if (skip == 0) {
                if (eventRunning) {
                    removeObject(enemy);
                } else {
                    obj->requestFadeRemove();
                }
            }
        } else if (obj->isReady() || obj->isLoadRequested()) {
            if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                obj->requestUnload();
            }
        }
    }
}

int cmpSortValue(const SortEntry& a, const SortEntry& b) {
    return a.mValue < b.mValue;
}

// Remove the enemies that do not belong to the current time of day.
void CfObjectManager::removeByPopTime(reslist<cf::CfObject*>* list) {
    int timeSkip = isPauseFlagSet(PAUSE_FLAG_TIME_SKIP) != 0;
    int clockBack = isPauseFlagSet(PAUSE_FLAG_CLOCK_BACK) != 0;
    if (!cf::CfGameManager::isSceneStopped() || timeSkip != 0) {
        if (clockBack == 0) {
            s32 timeOfDay = getClockTimeOfDay();
            cf::CBattleManager::getInstance();
            reslist<cf::CfObject*>::iterator it = list->begin();
            while (it != list->end()) {
                cf::CfObjectEne* enemy = static_cast<cf::CfObjectEne*>(*it);
                it++;
                if (!enemy->isRemoveRequested()) {
                    u8 popTime = enemy->getPopColumn("POP_TIME").b;
                    if (popTime != 0 && !cf::CfPopManager::isPopTime(timeOfDay, popTime) &&
                        enemy->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE)) {
                        enemy->setColiEnabled(0);
                        if (timeSkip != 0) {
                            enemy->requestRemove();
                        } else {
                            enemy->requestFadeRemove();
                        }
                    }
                }
            }
        }
    }
}

// Load the enemies and NPCs near the player and unload the others. Nothing changes during a chain attack.
void CfObjectManager::updateDispRange(cf::CfObjectMove* player) {
    if (player == nullptr) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    if (testManagerFlags(MANAGER_FLAG_NO_POP) == 0) {
        removeByPopTime(&mEneList);
    }
    if (gmShortRangeTimer > 0.0f) {
        float clockRate = getPlayClockRate();
        gmShortRangeTimer -= clockRate;
        if (gmShortRangeTimer < 0.0f) {
            gmShortRangeTimer = 0.0f;
        }
    }
    int chainAttack = 0;
    cf::CBattleManager* battle;
    if (!cf::CfGameManager::isEventRunning() && (battle = cf::CBattleManager::getInstance()) != nullptr) {
        chainAttack = battle->getChain()->isRunning();
    }
    if (chainAttack == 0) {
        ShownObjectList shown;
        collectShownObjects(player, &mEneList, &shown, sCurEneDispR);
        collectShownObjects(player, &mNpcList, &shown, sNpcReleaseR);
        loadNearestObjects(&shown);
    }
}

// Hide the enemies and NPCs around a target, or show them again (script command setDispOffArea).
void CfObjectManager::setDispOffArea(cf::CfObject* target, int enable, float distance) {
    if (enable) {
        mDispOffId = target->getObjectId();
        mDispOffDistance = distance;
    } else {
        mDispOffId = 0;
        mDispOffDistance = 0.0f;
        hideInArea(nullptr, &mEneList, enable, 0.0f);
        hideInArea(nullptr, &mNpcList, enable, 0.0f);
    }
    changeManagerFlags(MANAGER_FLAG_DISP_OFF_AREA, enable);
}

// Fades the objects of a list out while the target is near them, and in again afterwards.
void CfObjectManager::hideInArea(cf::CfObject* target, reslist<cf::CfObject*>* list, int enable, float limit) {
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* obj = *it;
        it++;
        if (!obj->isEventObject() && !cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT)) {
            bool collides = true;
            if (enable == 0) {
                if (obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0 && obj->getAppearAlpha() > 0.0f) {
                    static_cast<cf::CfObjectMove*>(obj)->fadeIn(20.0f);
                } else {
                    collides = false;
                }
            } else if (target != nullptr) {
                ml::CVec3 delta = *target->getPosVector() - *obj->getPosVector();
                float dist = delta.getLengthXZ();
                if (dist < limit) {
                    collides = false;
                    if (obj->testObjectFlags(cf::CfObject::OBJ_FADE_IN | cf::CfObject::OBJ_FADE_OUT) == 0 &&
                        obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0) {
                        float depth = limit - dist;
                        if (depth <= 2.0f) {
                            // They fade over the outer two metres.
                            float opacity = 0.5f * (2.0f - depth);
                            if (opacity < 0.0f) {
                                opacity = 0.0f;
                            }
                            obj->setTransparency(1.0f - opacity);
                        } else if (obj->getTransparency() < 1.0f) {
                            obj->setTransparency(1.0f);
                        }
                    }
                }
            }
            static_cast<cf::CfObjectMove*>(obj)->setColiEnabled(collides);
        }
    }
}

// Apply the hidden area to its list, or end it when the target is gone.
void CfObjectManager::updateDispOffArea() {
    if (testManagerFlags(MANAGER_FLAG_DISP_OFF_AREA) == 0) return;
    if (cf::CfGameManager::isSceneStopped()) return;
    cf::CfGameManager::setPartyVisible(0);
    cf::CfObject* target = findObjectById(mDispOffId);
    float limit = mDispOffDistance;
    if (target != nullptr) {
        hideInArea(target, &mEneList, 1, limit);
        hideInArea(target, &mNpcList, 1, limit);
    }
}

CfObjectManager* getGameMgr() { return getInstance(); }

reslist<cf::CfObject*>* getPcObjList() { return &getInstance()->mPcList; }

reslist<cf::CfObject*>* getEneObjList() { return &getInstance()->mEneList; }

reslist<cf::CfObject*>* getNpcObjList() { return &getInstance()->mNpcList; }

reslist<cf::CfObject*>* getObjKindList() { return &getInstance()->mObjKindList; }

reslist<cf::CfObject*>* getEffectObjList() { return &getInstance()->mEffectList; }

reslist<cf::CfObject*>* getAreaObjList() { return &getInstance()->mAreaList; }

reslist<cf::CfObject*>* getTboxObjList() { return &getInstance()->mTboxList; }

// The treasure boxes that come back when the player returns to their area.
reslist<cf::TboxInfo>* getTboxInfoList() { return &getInstance()->mTboxInfoList; }

reslist<cf::CfObject*>* findJumpAreas() {
    CfObjectManager* obj = getInstance();
    obj->collectJumpAreas();
    return &obj->mFoundAreas;
}

reslist<cf::CfObject*>* findAttrAreas(int id) {
    CfObjectManager* obj = getInstance();
    obj->collectAttrAreas(id);
    return &obj->mFoundAreas;
}

// First object of the list that is not about to be removed.
cf::CfObject* firstLiveObject(reslist<cf::CfObject*>* list) {
    if (list->empty()) {
        return nullptr;
    }
    cf::CfObject* item = *list->begin();
    if (item->isRemoveRequested()) {
        return nextLiveObject(list, item);
    }
    return *list->begin();
}

// Next object after obj that is not about to be removed.
cf::CfObject* nextLiveObject(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    if (obj == nullptr) {
        return nullptr;
    }
    reslist<cf::CfObject*>::iterator it = std::find(list->begin(), list->end(), obj);
    cf::CfObject* next = nullptr;
    if (it != list->end() && ++it != list->end()) {
        next = *it;
    }
    if (next != nullptr && next->isRemoveRequested()) {
        return nextLiveObject(list, next);
    }
    return next;
}

// Find an object by its id in the sorted ring.
cf::CfObject* CfObjectManager::findObject(int id) {
    if (id == 0) {
        return nullptr;
    }
    CfObjectManager* inst = ::getInstance();
    ObjectRing* ctx = &inst->mObjectsById;
    int lo = 0;
    unsigned long count = ctx->size();
    ctx->capacity();
    if (count == 0) {
        return nullptr;
    }
    cf::CfObject* entry = (*ctx)[0];
    if (entry->getObjectId() == (u32)id) {
        return entry;
    }
    if ((u32)id < entry->getObjectId()) {
        return nullptr;
    }
    entry = (*ctx)[(int)count - 1];
    if (entry->getObjectId() == (u32)id) {
        return entry;
    }
    if ((u32)id > entry->getObjectId()) {
        return nullptr;
    }
    int hi = (int)count;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        entry = (*ctx)[mid];
        int delta = (int)((u32)id - entry->getObjectId());
        if (delta == 0) {
            return entry;
        }
        if (delta < 0) {
            hi = mid - 1;
        }
        // The original tests the same difference again.
        if (delta >= 0) {
            lo = mid + 1;
        }
    }
    return nullptr;
}

cf::CfObject* gmFirstObject() { return firstLiveObject(&getInstance()->mObjList); }

// Next object of the list of all objects.
cf::CfObject* gmNextObject(cf::CfObject* obj) {
    return nextLiveObject(&getInstance()->mObjList, obj);
}

// Find an object by its id.
cf::CfObject* findObjectById(int id) {
    CfObjectManager* obj = getInstance();
    cf::CfObject* result = obj->findObject(id);
    bool valid = result != nullptr && !result->isRemoveRequested();
    return valid ? result : nullptr;
}

// Raises CfObjectPc::setupFrame on every listed player object whose data index matches itemId.
void setupPcFrame(u32 itemId, u32 frame) {
    gmGetWeaponTable();
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
        cf::CfObjectPc* pc = static_cast<cf::CfObjectPc*>(*it);
        if (itemId == pc->getDataIndex()) {
            pc->setupFrame(frame);
        }
    }
}

// Store the data of a treasure box so that it comes back when the player returns to the area.
void addTboxInfo(cf::CfObjectTbox* obj) {
    if (obj != nullptr) {
        getTboxInfoList()->push_back(*obj->getTboxInfo());
    }
}

// Empty the list of stored treasure boxes and allocate it again.
void clearTboxInfoList() {
    reslist<cf::TboxInfo>* list = getTboxInfoList();
    list->destroy();
    list->reserve(cf::CfRes::getAllocHandle(), MAX_TBOX_INFO);
}

// Forget the stored data of a treasure box.
void removeTboxInfo(cf::CfObject* obj) {
    if (obj == nullptr) {
        return;
    }
    CfObjectManager* manager = getInstance();
    for (reslist<cf::TboxInfo>::iterator it = manager->mTboxInfoList.begin(); it != manager->mTboxInfoList.end();) {
        if ((*it).mObjectId == obj->getObjectId()) {
            manager->mTboxInfoList.erase(it);
            return;
        } else {
            it++;
        }
    }
}

// Create the stored treasure boxes of the current area again.
void createAreaTboxes() {
    CfObjectManager* manager = getInstance();
    u16 mapId = gmGetMapId();
    u16 areaId = gmGetAreaId();
    for (reslist<cf::TboxInfo>::iterator it = manager->mTboxInfoList.begin(); it != manager->mTboxInfoList.end();
         it++) {
        if ((*it).mObjectId != 0) {
            continue;
        }
        if (mapId != (*it).mMapId) {
            continue;
        }
        if (areaId != (*it).mAreaId) {
            continue;
        }
        // One local for each argument.
        cf::TboxInfo* rotInfo = &*it;
        cf::TboxInfo* posInfo = &*it;
        cf::TboxInfo* rowInfo = &*it;
        cf::TboxInfo* rankInfo = &*it;
        cf::CfObjectTbox* obj = gmCreateTbox(rankInfo->mRank, rowInfo->mRow, &posInfo->mPos, rotInfo->mRotY);
        // The original does not test for null.
        obj->setPos(&(*it).mPos);
        obj->setRotY((*it).mRotY);
        obj->setObjScale(1.5f);
        obj->setLoadFlags(cf::CfObject::LOAD_SHOW_WHEN_LOADED, 1);
        obj->fadeIn(20.0f);
        (*it).mObjectId = obj->getObjectId();
    }
}

// Make room for another treasure box: remove the oldest one when the list is full.
void removeOldestTbox() {
    CfObjectManager* manager = getInstance();
    if (manager->mTboxInfoList.size() < MAX_TBOX_INFO) {
        return;
    }
    reslist<cf::TboxInfo>::iterator it = manager->mTboxInfoList.begin();
    if ((*it).mObjectId != 0) {
        cf::CfObject* tbox = findObjectById((*it).mObjectId);
        if (tbox != nullptr) {
            gmRemoveObject(tbox);
        }
    }
    manager->mTboxInfoList.erase(it);
}

cf::CfObject* firstPcObject() { return firstLiveObject(&getInstance()->mPcList); }

cf::CfObject* firstEneObject() { return firstLiveObject(&getInstance()->mEneList); }

cf::CfObject* firstNpcObject() { return firstLiveObject(&getInstance()->mNpcList); }

cf::CfObject* firstObjKindObject() { return firstLiveObject(&getInstance()->mObjKindList); }

cf::CfObject* firstEffectObject() { return firstLiveObject(&getInstance()->mEffectList); }

cf::CfObject* firstAreaObject() { return firstLiveObject(&getInstance()->mAreaList); }

cf::CfObject* firstTboxObject() { return firstLiveObject(&getInstance()->mTboxList); }

cf::CfObject* firstMapObject() { return firstLiveObject(&getInstance()->mMapList); }

// Next object of the list of each kind.
cf::CfObject* nextPcObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mPcList, obj);
}

cf::CfObject* nextEneObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mEneList, obj);
}

cf::CfObject* nextNpcObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mNpcList, obj);
}

cf::CfObject* nextObjKindObject(cf::CfObject* obj) {
    CfObjectManager* mgr = getInstance();
    return nextLiveObject(&mgr->mObjKindList, obj);
}

cf::CfObject* nextEffectObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mEffectList, obj);
}

cf::CfObject* nextAreaObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mAreaList, obj);
}

cf::CfObject* nextMapObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mMapList, obj);
}

cf::CfObject* nextTboxObject(cf::CfObject* obj) {
    CfObjectManager* ctx = getInstance();
    return nextLiveObject(&ctx->mTboxList, obj);
}

// The effects let go of a resource that is released.
void detachEffectResource(SchedResData* resource) {
    if (cf::CfGameManager::getEffectSystem() == nullptr) {
        return;
    }
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(firstEffectObject());
    while (eff != nullptr) {
        eff->detachResource(resource);
        eff = static_cast<cf::CfObjectEff*>(nextEffectObject(eff));
    }
}

// Release the resource of every enemy and NPC that uses the resource entry with this number.
void releaseResOfEntry(s32 entryNo) {
    if (entryNo < 0) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        reslist<cf::CfObject*>* list = i != 0 ? getNpcObjList() : getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
            cf::CfObjectMove* object = static_cast<cf::CfObjectMove*>(*it);
            if (entryNo == object->getResEntryNo()) {
                object->releaseRes();
            }
        }
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Whether a treasure box is inside the area. name-guess: only an inlined copy is left.
static bool isTboxInArea(cf::CfObjectColl* coll) {
    reslist<cf::CfObject*>* list = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (coll->hitTest(*it, nullptr, 0.0f)) {
            return true;
        }
    }
    return false;
}

// Squared horizontal length. name-guess: only an inlined copy is left.
static float lenXZSq(const ml::CVec3& v) {
    return v.x * v.x + v.z * v.z;
}

// Finds the areas the player stands in and does what they are for: landmarks, towns, loading ahead, the way to another
// map. Whether he is in any.
s32 CfObjectManager::updateAreas(cf::CfObjectMove* player) {
    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    bool inAnyArea = false;
    bool preloading = false;
    bool eventPreload = false;
    bool inAttrArea = false;
    bool inTown = false;
    bool onLandmark = false;

    bool realtimeEvent = gmTestGameFlags(GAME_MASK_REALTIME_EVENT);
    bool eventStarted = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    bool eligible = (gmGameFlags & GAME_FLAG_EVENT) != 0 || eventStarted || realtimeEvent;
    bool wasInTown = cf::CfGameManager::testGameFlagBit(6); // GAME_FLAG_IN_TOWN
    bool jumping = (gmGameFlags & (GAME_FLAG_MAP_JUMP | GAME_FLAG_GIMMICK_JUMP)) != 0;

    u32 isDark = gm->isFadeOutDone();
    bool isClear = gm->isFadeInDone();

    if (player == nullptr || !player->isReady()) {
        return 0;
    }
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0) {
        return 0;
    }
    if (jumping) {
        return 0;
    }

    int pushCount = 0;
    reslist<cf::CfObject*>* list = getAreaObjList();
    reslist<cf::CfObject*>::iterator node = list->begin();
    ml::CVec3 pushPos;
    pushPos.setZero();
    bool chainActive = false;

    // Nothing happens during a chain attack.
    if (cf::CBattleManager::getInstance() != nullptr) {
        chainActive = cf::CBattleManager::getInstance()->isChainActive();
    }

    cf::CfObjectActor* actor = getObjectActor(player);
    s32 inBattle = actor != nullptr ? actor->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) : 0;

    u32 leaderFree = cf::CfGameManager::isLeaderFree(0);
    float minDistSq = 1e+07f;
    bool found = false;
    cf::CfObjectColl* nearest = nullptr;

    while (node != list->end()) {
        cf::CfObjectColl* area = static_cast<cf::CfObjectColl*>(*node);
        if ((area->mKindFlags & cf::CfObject::KIND_POINT) == 0) {
            ml::CVec3 pos = *area->getPosVector();
            bool keep = true;
            if (area->mAreaType == cf::CfObjectColl::AREA_LANDMARK && leaderFree == 0) {
                keep = false;
            } else if (area->mAreaType == cf::CfObjectColl::AREA_ATTR) {
                keep = false;
                if ((u16)area->mAreaParam == 1) {
                    if (area->hitTest(player, nullptr, 0.0f)) {
                        minDistSq = 0.0f;
                        nearest = area;
                        found = true;
                        inAttrArea = true;
                    } else if (inBattle == 0 && area->hitTest(player, nullptr, 75.0f)) {
                        float d = lenXZSq(*player->getPosVector() - *area->getPosVector());
                        if (d < minDistSq) {
                            minDistSq = d;
                            nearest = area;
                        }
                        if (inBattle == 0 && area->hitTest(player, nullptr, 10.0f)) {
                            if (!eligible && isClear) {
                                inAttrArea = true;
                            }
                        }
                    }
                }
            }
            if (chainActive) {
                keep = false;
            }
            // The original makes this test for rejected objects too.
            int inside = area->hitTest(player, nullptr, 0.0f);
            if (keep && inside != 0) {
                inAnyArea = true;
                u32 areaParam = area->mAreaParam;
                if (area->mAreaType == cf::CfObjectColl::AREA_TOWN) {
                    if (!eligible) {
                        cf::CfGameManager::startAreaScript(
                            area->mNames[0].c_str(), area->mNames[1].c_str(), area->mObjectId);
                    }
                    inTown = true;
                }
                s32 type = area->mAreaType;
                if (type == cf::CfObjectColl::AREA_LANDMARK && !eligible && isDark == 0 && leaderFree != 0 && !found) {
                    if (!area->isFlagSet(cf::CfObject::OBJ_AREA_ENTERED)) {
                        area->mObjectFlags |= cf::CfObject::OBJ_AREA_ENTERED;
                        if ((area->mAreaFlags &
                             (cf::CfObjectColl::AREA_FOUND_LANDMARK | cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                            setGameFlag(FLAG_LAST_LANDMARK, area->mAreaParam >> 16);
                        }
                        if (area->isLandmarkFound()) {
                            CUIWindowManager::createLandTelop(area->mAreaParam >> 16, 1);
                        } else {
                            area->setLandmarkFound(1);
                            if ((area->mAreaFlags &
                                 (cf::CfObjectColl::AREA_FOUND_LANDMARK |
                                  cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                                // Awards for landmarks and locations found.
                                u32 n = cf::CfGameManager::getAwardCount(AWARD_PLACES_1) + 1;
                                cf::CfGameManager::setAwardCount(AWARD_PLACES_1, n);
                                if (n == 1) {
                                    cf::CfGameManager::queueAward(AWARD_PLACES_1);
                                } else if (n == 10) {
                                    cf::CfGameManager::queueAward(AWARD_PLACES_10);
                                } else if (n == 40) {
                                    cf::CfGameManager::queueAward(AWARD_PLACES_40);
                                } else if (n == 80) {
                                    cf::CfGameManager::queueAward(AWARD_PLACES_80);
                                } else if (n == 150) {
                                    cf::CfGameManager::queueAward(AWARD_PLACES_150);
                                }
                            }
                            if ((area->mAreaFlags & cf::CfObjectColl::AREA_FOUND_LOCATION) != 0) {
                                // Awards for locations alone.
                                u32 n = cf::CfGameManager::getAwardCount(AWARD_LOCATIONS_1) + 1;
                                cf::CfGameManager::setAwardCount(AWARD_LOCATIONS_1, n);
                                if (n == 1) {
                                    cf::CfGameManager::queueAward(AWARD_LOCATIONS_1);
                                } else if (n == 6) {
                                    cf::CfGameManager::queueAward(AWARD_LOCATIONS_6);
                                } else if (n == 12) {
                                    cf::CfGameManager::queueAward(AWARD_LOCATIONS_12);
                                }
                            }
                        }
                    }
                    onLandmark = true;
                    cf::CfGameManager::setLastLandmarkId(area->mAreaParam >> 16);
                } else if (areaParam != 0) {
                    u32 mapId = Tok_GetParam1(areaParam);
                    u32 areaId = Tok_GetParam2(areaParam);
                    u32 eventId = Tok_GetParam3(areaParam);
                    if (type == cf::CfObjectColl::AREA_EVENT) {
                        cf::CfGameManager::preloadEvent(mapId, areaId, eventId);
                        eventPreload = true;
                    } else if (type == cf::CfObjectColl::AREA_MAP_PRELOAD && !realtimeEvent && !eventStarted) {
                        if (!gmGameFlags.test(GAME_FLAG_EVENT_SEQUENCE) && !eventPreload && !inAttrArea &&
                            !gmGameFlags.test(GAME_FLAG_EVENT_PRELOADED)) {
                            cf::CfRes::freePreloadsOutsideEvent();
                            cf::CfGameManager::preloadMap(mapId, areaId, 0);
                            preloading = true;
                        }
                    } else if (type == cf::CfObjectColl::AREA_MAP_JUMP && !realtimeEvent && !eventStarted) {
                        ml::CVec3 jumpPos = area->getLerpPos();
                        cf::CfGameManager::jumpMapFromField(mapId, areaId, &jumpPos, area->mNames[0].c_str(),
                                                            area->mJumpYaw);
                    } else if (type == cf::CfObjectColl::AREA_WARP && !realtimeEvent && !eventStarted) {
                        if (!isTboxInArea(area) && (gmGameFlags & GAME_FLAG_TBOX_OPENING) == 0) {
                            ml::CVec3 warpPos = area->getLerpPos();
                            float yaw = area->mJumpYaw;
                            cf::CfGameManager::jumpMapWithEffect(
                                mapId, areaId, &warpPos, area->mNames[0].c_str(), area->mEffectOut,
                                area->mSoundOut, area->mEffectIn, area->mSoundIn, yaw);
                        }
                    }
                } else {
                    if ((area->mObjectFlags & cf::CfObject::OBJ_AREA_PUSHES) != 0) {
                        pushCount++;
                        pushPos += pos;
                    }
                }
            } else {
                if (area->mAreaType == cf::CfObjectColl::AREA_LANDMARK && inside == 0) {
                    area->mObjectFlags &= ~cf::CfObject::OBJ_AREA_ENTERED;
                }
            }
        }
        ++node;
    }

    if (pushCount > 0) {
        // Between all areas that push him.
        pushPos /= (float)pushCount;
        player->warp(&pushPos);
    }

    bool preloadsParty = false;
    if (!preloading && !eligible && isClear && nearest != nullptr) {
        gm->preloadPartyModels();
        preloadsParty = true;
    }
    if (!preloadsParty) {
        gmPauseFlags &= ~PAUSE_FLAG_PARTY_PRELOADED;
    }
    if (!onLandmark && !eligible && isDark == 0) {
        cf::CfGameManager::setLastLandmarkId(0);
    }
    if (!preloading) {
        gmGameFlags &= ~GAME_FLAG_MAP_PRELOADED;
    }
    if (!eventPreload) {
        gmGameFlags &= ~GAME_FLAG_EVENT_PRELOADED;
    }
    if (!inTown) {
        gm->stopAreaScript();
        if (wasInTown) {
            gmGameFlags |= GAME_FLAG_RESTART_BGM;
        }
    }
    return inAnyArea;
}

// Outside of battles the members in reserve recover, and are revived when they have fallen.
void refreshPartyStatus() {
    if (cf::CfGameManager::isSceneStopped() || cf::CfGameManager::isInBattle()) {
        return;
    }
    cf::CtrlObjectParamPartyIds* ids = &cf::CtrlObjectParamWork::getSlots()->ids;
    float threshold = 0.0f;
    for (int i = 0; i < 6; i++) {
        s32 charaId = ids->reserve[i];
        if (0 >= charaId) continue;
        if (13 < charaId) continue;
        cf::CtrlObjectParamEntry* chara = cf::CtrlObjectParamWork::getCharEntry((u16)charaId);
        u32 state = *chara->mParam.mObjectState->getObjState();
        if (testActorStatus(&chara->mParam, &state, cf::ACTOR_STATE_DEFEATED) ||
            chara->mParam.getHp() <= threshold) {
            chara->mParam.revive(1);
            chara->mParam.clearRecasts();
            chara->mParam.clearTimedStatuses();
        } else if (!chara->mParam.isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY)) {
            chara->mParam.enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
        chara->mParam.updateTick(1, cf::CfRes::getScene()->getFrameDelta());
    }
}

// Updates all objects, then removes those that asked for it.
void CfObjectManager::updateObjects(cf::CfObjectMove* player, int skipEnemies) {
    updateDispRange(player);
    updateDispOffArea();
    cf::CfRes::getScene()->findCamera(-1);
    bool mapReady = cf::CfGameManager::isMapReady();
    setOnlyNamedShown(0);
    reslist<cf::CfObject*>::iterator it;
    ResInfoTable* resources = cf::CfRes::getTable();
    if (resources != nullptr) {
        resources->clearUseCounts();
    }

    it = mObjList.begin();
    while (it != mObjList.end()) {
        reslist<cf::CfObject*>::iterator current = it;
        cf::CfObject* object = *it;
        ++it;
        u32 nextId = 0;
        if (it != mObjList.end()) {
            nextId = (*it)->mObjectId;
        }

        if ((object->mKindFlags & cf::CfObject::KIND_MAP) != 0 || mapReady) {
            u32 objectFlags = object->mObjectFlags;
            if ((objectFlags & cf::CfObject::OBJ_REMOVE) == 0) {
                if ((object->mKindFlags & cf::CfObject::KIND_ENE) == 0 || skipEnemies == 0) {
                    object->update();
                    // The update has removed the next object: go on from this one.
                    if (nextId != 0 && findObject((int)nextId) == nullptr) {
                        it = ++current;
                    }
                }
            } else if ((objectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
                if ((object->mKindFlags & cf::CfObject::KIND_TBOX) != 0 &&
                    static_cast<cf::CfObjectMove*>(object)->mTarget[0] != nullptr) {
                    static_cast<cf::CfObjectMove*>(object)->mTarget[0]->tickAnimFrame();
                }
                object->updateFade();
            }
        }

        if ((object->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
            cf::CfObjectMove* move = getMoveObject(object);
            if (move != nullptr && move->mModel != nullptr) {
                if ((move->mObjectFlags & cf::CfObject::OBJ_FADE_OUT) == 0) {
                    if (move->getTransparency() >= 1.0f) {
                        object->mObjectFlags &= ~cf::CfObject::OBJ_FADE_REMOVE;
                    } else {
                        move->fadeOut(20.0f);
                    }
                }
            } else {
                object->mObjectFlags &= ~cf::CfObject::OBJ_FADE_REMOVE;
            }
        } else if ((object->mObjectFlags & cf::CfObject::OBJ_REMOVE) != 0) {
            for (reslist<cf::IFactoryEvent*>::iterator q = mFactoryEvents.begin(); q != mFactoryEvents.end(); ++q) {
                (*q)->FactoryEvent2(object);
            }
            removeObject(object);
        }
    }

    refreshPartyStatus();
    if (isOnlyNamedShown()) {
        setOnlyNamedShown(1);
    }
    cf::CfObject* map = firstMapObject();
    if (map != nullptr) {
        if (map->isReady()) {
            updateAreas(player);
        }
    }
    updateManagers();
    if (map != nullptr) {
        static_cast<cf::CfObjectMap*>(map)->refreshRegion();
    }
    if (resources != nullptr) {
        if (!cf::CfGameManager::isSceneStopped() &&
            (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) == 0) {
            resources->update();
        }
    }
    sEffectCount = mEffectList.size();
}

// Empty in the original.
void CfObjectManager::factoryEventNopA() {}

void CfObjectManager::factoryEventNopB() {}

// Register a listener that is told about created and removed objects.
void CfObjectManager::registerFactoryEvent(cf::IFactoryEvent* event) {
    if (event == nullptr) {
        return;
    }
    ensureFactoryPool();
    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin(); it != mFactoryEvents.end(); ++it) {
        if (*it == event) {
            return; // already registered
        }
    }
    mFactoryEvents.push_back(event);
}

void CfObjectManager::unlinkFactory(cf::IFactoryEvent* event) {
    mFactoryEvents.remove(event);
}

// Whether the pointer is a valid address and still belongs to a listed object.
bool isLiveObject(cf::CfObject* obj) {
    CfObjectManager* inst = CfObjectManager::getInstance();

    // Aligned, and inside MEM1 or MEM2.
    u32 a = (u32)obj;
    if ((a & 3) != 0 || 0x80000000 > a || 0x93800000 <= a) {
        return false;
    }

    return inst->findObject(obj->mObjectId) != nullptr;
}

// Group data of an enemy group, null without a group manager.
cf::CfPartyInfo* findPartyInfo(u32 id) {
    cf::CfPartyInfo* result = nullptr;

    cf::CfPopManager* popManager = CfObjectManager::getInstance()->mPopManager;
    if (popManager != nullptr) {
        result = popManager->findParty(id);
    }

    return result;
}

// Group data of the group the enemy belongs to.
cf::CfPartyInfo* findPartyInfoOf(cf::CfObjectEne* obj) {
    u16 id = obj->mPopSerial;
    cf::CfPartyInfo* result = nullptr;

    cf::CfPopManager* popManager = CfObjectManager::getInstance()->mPopManager;
    if (popManager != nullptr) {
        result = popManager->findParty(id);
    }

    return result;
}

// Leader of the group the enemy belongs to.
cf::CfObjectActor* findPartyLeaderOf(cf::CfObjectEne* obj) {
    cf::CfObjectActor* result = nullptr;

    cf::CfPopManager* popManager = CfObjectManager::getInstance()->mPopManager;
    if (popManager != nullptr) {
        result = popManager->findPartyLeader(obj);
    }

    return result;
}

// Find a party member or an enemy by its row number.
cf::CfObjectActor* findPcByDataId(s32 id) {
    if (id == 0) {
        return nullptr;
    }
    CfObjectManager::getInstance();
    cf::CfObject* obj = firstPcObject();
    while (obj != nullptr) {
        if (id == obj->mDataIndex) {
            return getObjectActor(obj);
        }
        CfObjectManager::getInstance();
        obj = nextPcObject(obj);
    }
    return nullptr;
}

cf::CfObjectActor* findEneByDataId(s32 id) {
    if (id == 0) {
        return nullptr;
    }
    CfObjectManager::getInstance();
    cf::CfObject* obj = firstEneObject();
    while (obj != nullptr) {
        if (id == obj->mDataIndex) {
            return getObjectActor(obj);
        }
        CfObjectManager::getInstance();
        obj = nextEneObject(obj);
    }
    return nullptr;
}

// Whether every enemy that should be there is loaded. Only the third such call returns true.
bool isPopReady() {
    if ((gmGameFlags & GAME_FLAG_EVENT) != 0) {
        cf::CfRes::tryFreeEventPreloads();
    }
    if ((gmPauseFlags & PAUSE_FLAG_WAIT_POP) != 0 && isOnlyNamedShown() != 0) {
        return false;
    }
    CfObjectManager* manager = CfObjectManager::getInstance();
    if (manager->mPopManager != nullptr) {
        manager->mPopManager->update(sCurEneDispR);
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    float zero = 0.0f;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getObjectEne(*it);
        if (obj == nullptr) {
            continue;
        }
        if (((obj->mObjectFlags & cf::CfObject::OBJ_REMOVE) != 0) ||
            ((obj->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0)) {
            continue;
        }
        if (obj->isReady()) {
            continue;
        }
        if (!obj->isNamed4to8()) {
            // Those that are not to be loaded or are there already do not count.
            if ((obj->mLoadFlags & cf::CfObject::LOAD_UNLOAD) != 0 ||
                (obj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) == 0 ||
                (obj->mLoadFlags & cf::CfObject::LOAD_REQUEST) == 0 || obj->isVisible()) {
                continue;
            }
            if (obj->mTarget[0] != nullptr) {
                continue;
            }
        } else {
            if (obj->isModelLoaded()) {
                continue;
            }
            if (obj->isVisible() && zero == obj->getTransparency()) {
                continue;
            }
        }
        return false;
    }
    bool ready = true;
    u16 wait = manager->mPopReadyWait;
    if (wait < 2) {
        manager->mPopReadyWait = wait + 1;
        ready = false;
    }
    return ready;
}

bool isNearPopReady() {
    s32 onlyNamed = isOnlyNamedShown();
    CfObjectManager* manager = CfObjectManager::getInstance();
    // Loading may be skipped without room for a file.
    if ((gmPauseFlags & PAUSE_FLAG_LOW_MEMORY) != 0 && onlyNamed == 0 && manager->mPurgeTimer == 0) {
        return true;
    }
    float clockRate = getPlayClockRate();
    sPopWaitTime += clockRate;
    if (sPopWaitTime > 180.0f) {
        return true;
    }
    if (manager->mPopManager != nullptr) {
        manager->mPopManager->update(sCurEneDispR);
    }
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    reslist<cf::CfObject*>* list = getEneObjList();
    s32 count = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getObjectEne(*it);
        if (obj != nullptr) {
            count++;
            u32 objectFlags = obj->mObjectFlags;
            // Objects about to be removed do not count.
            if ((objectFlags & cf::CfObject::OBJ_REMOVE) == 0 && (objectFlags & cf::CfObject::OBJ_FADE_REMOVE) == 0 &&
                !obj->isReady()) {
                // Named enemies only count near the player.
                if (obj->isNamed4to8()) {
                    // Near the player, and not far above or below him.
                    if (player != nullptr) {
                        ml::CVec3 delta = *player->getPosVector() - *obj->getPosVector();
                        if (delta.x * delta.x + delta.z * delta.z > 5640.01f) {
                            continue;
                        }
                        if (ml::math::abs(delta.y) > 15.0f) {
                            continue;
                        }
                        return false;
                    }
                } else if (!obj->isModelLoaded() &&
                           (obj->mLoadFlags & cf::CfObject::LOAD_UNLOAD) == 0 &&
                           (obj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) != 0 &&
                           (obj->mLoadFlags & cf::CfObject::LOAD_REQUEST) != 0 &&
                           !obj->isVisible() && obj->mTarget[0] == nullptr &&
                           count < 4) {
                    // Only the first three enemies are waited for.
                    return false;
                }
            }
        }
    }
    return true;
}

#pragma dont_inline on  // noinline-ok: see allocFactoryPool

// Forwarders to the manager.
void gmInitManager() { getInstance()->initManager(); }

void gmTermManager() {
    getInstance()->termManager();
}

void gmUpdateObjects(cf::CfObjectMove* player, int skipEnemies) {
    CfObjectManager* obj = getInstance();
    obj->updateObjects(player, skipEnemies);
}

void gmCallNopA() { getInstance()->factoryEventNopA(); }

void gmCallNopB() { getInstance()->factoryEventNopB(); }

void gmRemoveAllObjects() { getInstance()->removeAllObjects(); }

void gmResetManagers() {
    getInstance()->resetManagers();
}

void gmAddPopId(u32 id) {
    getInstance()->addPopId(id);
}

void gmRemoveObject(cf::CfObject* obj) {
    getInstance()->removeObject(obj);
}

void gmRemoveByKind(u32 mask) {
    getInstance()->removeByKind(mask);
}

void gmRemoveAttrAreas(u32 areaParam) {
    getInstance()->removeAttrAreas(areaParam);
}

void gmRemoveEventAreas(const char* name) {
    getInstance()->removeEventAreas(name);
}

cf::CfObjectMap* gmCreateMapFromToken(u32 token) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setHeadRes(token);
    return static_cast<cf::CfObjectMap*>(getInstance()->createObject(cf::CfObject::KIND_MAP, &rec, nullptr));
}

cf::CfObjectMap* gmCreateMap(u32 mapId, u32 areaId) {
    return gmCreateMapFromToken(packMapToken(mapId, areaId));
}

cf::CfObjectColl* gmCreateAttrArea() {
    return static_cast<cf::CfObjectColl*>(getInstance()->createObject(cf::CfObject::KIND_ATTR, nullptr, nullptr));
}

// Create a treasure box. The row selects its contents.
cf::CfObjectTbox* gmCreateTbox(u32 rank, u32 row, const ml::CVec3* pos, float angle) {
    u32 modelRes = packFourFields(RES_KIND_MODEL_OBJ, 83, 0, rank);
    u32 motionRes = packFourFields(RES_KIND_MOTION_OBJ, 83, 0, rank);
    CfSpawnRecord rec;
    rec.clear();
    rec.setHeadRes(modelRes);
    rec.setMotionRes(motionRes);
    CfObjectManager* manager = getInstance();
    cf::CfObjectTbox* obj =
        static_cast<cf::CfObjectTbox*>(manager->createObject(cf::CfObject::KIND_TBOX, &rec, nullptr));
    if (obj != nullptr) {
        obj->setTboxRank(rank);
        u16 areaId = gmGetAreaId();
        u16 mapId = gmGetMapId();
        obj->setTboxArea(mapId, areaId);
        obj->setTboxId(obj->getObjectId());
        obj->setTboxRow(row);
        obj->setTboxPos(pos);
        obj->setTboxRotY(angle);
        obj->setImpl(new (cf::CfRes::getHeapHandle()) cf::CfObjectImplTbox);
    }
    return obj;
}

// Create the object a spawn record describes; the type in its resource token selects the class.
cf::CfObject* gmCreateObject(const CfSpawnRecord* record, cf::CfObjectImpl* impl) {
    u32 kind = getTagKind(record->getHeadRes());
    u32 mask = 0;
    switch (kind) {
    case RES_KIND_MODEL_PC: mask = cf::CfObject::KIND_PC; break;
    case RES_KIND_MODEL_NPC: mask = cf::CfObject::KIND_NPC; break;
    case RES_KIND_MODEL_ENE: mask = cf::CfObject::KIND_ENE; break;
    case RES_KIND_MODEL_OBJ: mask = cf::CfObject::KIND_OBJ; break;
    case RES_KIND_EFFECT_MAP: mask = cf::CfObject::KIND_MAP_EFFECT | cf::CfObject::KIND_EFFECT; break;
    case RES_KIND_EFFECT_COMMON: mask = cf::CfObject::KIND_COMMON_EFFECT | cf::CfObject::KIND_EFFECT; break;
    case RES_KIND_EFFECT_PC:
    case RES_KIND_EFFECT_ENE:
    case RES_KIND_EFFECT_NPC: mask = cf::CfObject::KIND_CHARA_EFFECT | cf::CfObject::KIND_EFFECT; break;
    }
    return getInstance()->createObject(mask, record, impl);
}

// Same from two resource tokens.
cf::CfObject* gmCreateObjectFromTokens(u32 modelRes, u32 motionRes, cf::CfObjectImpl* impl) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setHeadRes(modelRes);
    rec.setMotionRes(motionRes);
    return gmCreateObject(&rec, impl);
}

// Turn the red monochrome display of the map and of its objects on or off.
void gmSetMono(u32 enable) {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(cf::CfObjEnumList::ENUM_MAP | cf::CfObjEnumList::ENUM_OBJ, 0);
    for (u32 i = 0; i < holder.get()->getObjCount(); i++) {
        cf::CfObject* obj = findObjectById(holder.get()->getObjectIdAt(i));
        cf::CfObjectModel* model = dynamic_cast<cf::CfObjectModel*>(obj);
        if (model != nullptr) {
            model->setMono(enable);
        }
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

u32 cf::CfObjEnumList::getObjCount() { return mObjList.mCount; }

// Range test with the narrow vertical limit.
bool isInRangeLowY(f32 range, const ml::CVec3* posA, const ml::CVec3* posB, int isEnemy, int isFar, f32* outDist,
                   u8* outBlocked) {
    return isInDispRange(1, range, *posA, *posB, isEnemy, isFar, outDist, outBlocked);
}

// Range test with the full vertical limit.
bool isInRangeFullY(f32 range, const ml::CVec3* posA, const ml::CVec3* posB, int isEnemy, int isFar, f32* outDist,
                    u8* outBlocked) {
    return isInDispRange(0, range, *posA, *posB, isEnemy, isFar, outDist, outBlocked);
}

// Removes every entry with this object. The original has its own copy of reslist::remove here.
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key) {
    _reslist_node<cf::CfObject*>* head = list->mStartNodePtr;
    _reslist_node<cf::CfObject*>* next;
    _reslist_node<cf::CfObject*>* cur = head->mNext;
    while (cur != head) {
        next = cur->mNext;
        if (cur->mItem == key) {
            _reslist_node<cf::CfObject*>* prev = cur->mPrev;
            prev->mNext = next;
            next->mPrev = prev;
            list->freeNode(cur);
        }
        cur = next;
    }
}

void clearFixStrBuf(ml::FixStr<64>* str) {
    str->clear();
}
