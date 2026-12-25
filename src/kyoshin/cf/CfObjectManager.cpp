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
#include "monolib/effect/EffectScene.hpp"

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
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include <kyoshin/cf/CfGameManager.hpp>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

#include "kyoshin/cf/CfMapMineManager.hpp"
#include "kyoshin/cf/CtrlObjectParam.hpp"
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"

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
CFlag32 gEventSequenceFlags;
u32 sBecListNodeCount;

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
    gEventSequenceFlags.clear();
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
    allocFactoryPool(&mTboxList, 0x14);
    allocFactoryPool(&mFoundAreas, 0x80);
    mTboxInfoList.reserve(cf::CfRes::getAllocHandle(), 0x14);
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
    sBecListNodeCount = 0;
    resetObjectSerial();
    cf::CfRes::initResEntries(-1);
    cf::CfRes::initTblEntries(-1);
    gflag_setBits(1);
    ensureFactoryPool();

    // Drain the IFactoryEvent queue, invoking FactoryEvent3 on each entry.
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
    gflagClearAll();

    // Drain the queue firing FactoryEvent4, then destroy the queue list.
    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin();
         it != mFactoryEvents.end(); ++it) {
        (*it)->FactoryEvent4();
    }
    mFactoryEvents.destroy();
}

// Remove all objects and clear every list.
void CfObjectManager::removeAllObjects() {
    removeByKind(0x10000 - 0x201);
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
    sBecListNodeCount = 0;
    for (reslist<cf::TboxInfo>::iterator it = mTboxInfoList.begin(); it != mTboxInfoList.end(); it++) {
        (*it).mObjectId = 0;
    }
}

void CfObjectManager::clearTbox() {
    clearTboxInfoList();
    removeByKind(0x100);
}

// Reset the display range and the managers.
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

// Set or clear event sequence flag 8, never while an event runs.
void maybeNullThenFlag(int on) {
    if (gflagTestBit6()) {
        on = 0;
    }
    gflagSetOrClear(8, on);
}

s32 gflagGateMask8() {
    if (gflagTestBit6()) {
        return 0;
    }
    return gflagHasMask(8);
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

// Once per frame: load the enemy groups again when resources or the scene ask for it, otherwise update the
// managers for gimmicks, items, mines and enemy groups.
void CfObjectManager::updateManagers() {
    cf::CfObjectMap* mgrObj = cf::CfGameManager::getMap();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (CfRes_isInRealtimeEvent()) {
        cf::CfPopManager::requestScan(1);
        cf::CfGameManager::disableGameFlag(GAME_FLAG_MINING);
        mPopReadyWait = 0;
        return;
    }
    if (mgrObj == nullptr || player == nullptr || !mgrObj->isReady() || !player->isReady()) {
        mPopReadyWait = 0;
        return;
    }
    if (cf::CfGameManager::isSceneStopped() != 0) {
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
    if (gflagHasMask(2) == 0) {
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
        gflagClearMask(2);
        if (strcmp(name, "poptest") == 0) {
            gmStartPop();
        }
    } else {
        clearFixStrBuf(&obj->mPopSheet);
        gflag_setBits(2);
    }
}

// Load the enemy groups of the sheet and create the items, mines and gimmicks of the map.
void gmStartPop() {
    CfObjectManager* obj = getInstance();
    if (gflagHasMask(2) == 0) {
        obj->resetManagers();
        obj->loadPopTable();
    }
    obj->createMapItems();
    obj->scanMapMines();
    obj->createGimmicks();
}

void CfObjectManager::loadPopTable(){if (mPopManager){mPopManager->loadPoints();}}

void CfObjectManager::removePopEnemies(){if (mPopManager){mPopManager->removeAll();}}

// Let the enemy groups that wait appear.
void CfObjectManager::updatePopEnemies() {
    if (mPopManager == nullptr) return;
    mPopManager->update(sCurEneDispR);
}

// Create the items lying on the map.
void CfObjectManager::createMapItems() {
    if (cf::CfGameManager::isMapReady() == 0) {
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
        mHikariItemManager->setFlagBit1();
    }
}

void CfObjectManager::createGimmicks(){if (mGimmickGlobal){mGimmickGlobal->spawnAll();}}

void CfObjectManager::updateGimmickGlobal(){if (mGimmickGlobal){mGimmickGlobal->updateGlobal();}}

// Look for mines near the player.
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
    u32 dataId = 0;
    u32 resourceId = 0;
    if (record != nullptr) {
        resourceId = record->mMotionRes;
        dataId = record->getHeadRes();
    }

    switch (kind) {
    case cf::CfObject::KIND_MAP:
        obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectMap();
        if (obj != nullptr) {
            obj->mResToken = dataId;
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
        u32 pcId = Tok_GetParam1(dataId);
        if (obj == nullptr) break;

        // Party member 3 leaves and 8 joins at story step 0x2A; outside that they get no slot.
        int slot = -1;
        bool needSlot = true;
        if (pcId == 3 && cf::CfGameManager::getStoryProgress() >= 0x2a) {
            needSlot = false;
        } else if (pcId == 8 && cf::CfGameManager::getStoryProgress() < 0x2a) {
            needSlot = false;
        } else {
            slot = cf::CfRes::acquireSlot(pcId, 1, 0);
            if (slot < 0) {
                cfResNopValueSink(0);
            }
        }

        int hash = -1;
        int handle = -1;
        int wasLoaded = 0;
        if (res != nullptr && slot >= 0 && record->mIsNpc == 0) {
            wasLoaded = cf::CfRes::hasTblHandle(resourceId);
            handle = cf::CfRes::registerTblHandle(resourceId);
            if (handle >= 0) {
                hash = cf::CfRes::getTable()->getPcEntryIndex(slot);
            }
            if (handle < 0) {
                slot = -1;
            }
        }

        if (slot >= 0) {
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            move->setResEntrySerial(hash);
            move->setResEntryIndex(slot);
            move->setSharedSlot(handle);
            setSpawnParts(move, record);
            move->mObjectId = mObjectSerial;
            move->mWeaponMounts[0] = record->mRightMount;
            move->mWeaponMounts[1] = record->mLeftMount;
            move->mWeaponIds[0] = record->mRightWeapon;
            move->mWeaponIds[1] = record->mLeftWeapon;
            if (handle >= 0) {
                ResInfoEntry* motionEntry = cf::CfRes::tryGetPcMotionEntry(slot);
                ResInfoEntry* weaponMotionEntry = cf::CfRes::tryGetPcWeaponMotionEntry(slot);
                ResInfoEntry* battleMotionEntry = cf::CfRes::tryGetPcBattleMotionEntry(slot);
                ResInfoEntry* soundEntry = cf::CfRes::tryGetPcSoundEntry(slot);
                effectEntry = cf::CfRes::tryGetPcEffectEntry(slot);
                motionEntry->mIndex = handle;
                weaponMotionEntry->mIndex = handle;
                battleMotionEntry->mIndex = handle;
                soundEntry->mIndex = handle;
                effectEntry->mIndex = handle;
                mask = 0x2;
                if (!wasLoaded) {
                    effectEntry->releaseCachedBase(true);
                    motionEntry->mResId = 0;
                    weaponMotionEntry->mResId = 0;
                    battleMotionEntry->mResId = 0;
                    effectEntry->mResId = 0;
                    soundEntry->mResId = 0;
                    // Take the handle away from every other slot.
                    for (int i = 0; i < 7; i++) {
                        if (i == slot) continue;
                        ResInfoEntry* otherMotion = cf::CfRes::tryGetPcMotionEntry(i);
                        if (otherMotion->mIndex != handle) continue;
                        ResInfoEntry* otherWeaponMotion = cf::CfRes::tryGetPcWeaponMotionEntry(i);
                        ResInfoEntry* otherBattleMotion = cf::CfRes::tryGetPcBattleMotionEntry(i);
                        ResInfoEntry* otherSound = cf::CfRes::tryGetPcSoundEntry(i);
                        ResInfoEntry* otherEffect = cf::CfRes::tryGetPcEffectEntry(i);
                        otherEffect->releaseCachedBase(true);
                        otherMotion->mResId = 0;
                        otherWeaponMotion->mResId = 0;
                        otherBattleMotion->mResId = 0;
                        otherEffect->mResId = 0;
                        otherSound->mResId = 0;
                        otherMotion->mIndex = 0;
                        otherWeaponMotion->mIndex = 0;
                        otherBattleMotion->mIndex = 0;
                        otherSound->mIndex = 0;
                        otherEffect->mIndex = 0;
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
            move->setResEntrySerial(hash);
            move->setResEntryIndex(slot);
            move->setSharedSlot(handle);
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
            if (kind == 0x4) {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectEne();
            } else {
                obj = new ((unsigned long)cf::CfRes::getHeapHandle()) cf::CfObjectNpc(0);
            }
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            if (move != nullptr) {
                move->setResEntrySerial(0);
                move->setResEntryIndex(-1);
                move->setResId(0, resourceId);
                move->setResId(1, dataId);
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
                object->setup(dataId, resourceId);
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
                tbox->setup(dataId, resourceId);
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
                effect->mDataIndex = Tok_GetParam3(resourceId);
                effect->mResToken = dataId;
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
        obj->mResToken = dataId;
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
        // Scan the game-manager list once, remembering the position after
        // the last object of each family; a node of neither family ends the
        // scan.
        reslist<cf::CfObject*>::iterator itMain(nullptr);
        reslist<cf::CfObject*>::iterator itOther(nullptr);
        for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
            cf::CfObject* node = *it++;
            if (node->isMapKind()) {
                itMain = it;
            } else if (node->isPcKind()) {
                itOther = it;
            } else {
                break;
            }
        }
        // Insert after the last same-family object (or append when the scan
        // found none).
        if (itOther != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(itOther, obj);
        } else if (itMain != reslist<cf::CfObject*>::iterator(nullptr)) {
            mObjList.insert(itMain, obj);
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
        cf::CfRes::decResRefByHandle(obj->getDataIndex());
        if (id >= 0) {
            cf::CfRes::decTblRefByIdx(id);
        }
    } else if (obj->isHumanNpc()) {
        cf::CfRes::decResRefByHandle(obj->getDataIndex());
    } else if (obj->isEneKind()) {
        cf::CfObjectEne* container = static_cast<cf::CfObjectEne*>(obj);
        bool busy = container->isDead() != 0 || container->isMarkedDefeated() != 0;
        if (!busy) {
            cf::CfPopManager::removeEnemy(container, 1);
        } else {
            if (container->getSoundRecord() >= 0) {
                cf::CfSoundMan::stopSoundSlots(container->getSoundRecord(), container->getObjectId(), 0xa);
            }
            cf::CfPartyInfo* voice = findPartyInfoOf(container);
            if (voice != nullptr && voice->findMemberId(container->getObjectId()) >= 0) {
                cf::CfPopManager::defeatEnemy(container, 0, 0);
            }
        }
    }
    // Drain the factory-event queue, firing each payload's remove callback.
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

// Remove every object whose kind flags match the mask.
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
void CfObjectManager::removeAttrAreas(u32 value) {
    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;
        if (data->mAreaType == cf::CfObjectColl::AREA_ATTR && (s32)value == (s32)(u16)data->mAreaParam) {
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

// Fill the C28 reslist
void CfObjectManager::collectAttrAreas(int id) {
    mFoundAreas.clear();

    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end(); ++it) {
        cf::CfObject* data = *it;
        cf::CfObjectColl* payload = static_cast<cf::CfObjectColl*>(data);
        if (payload->mAreaType == cf::CfObjectColl::AREA_ATTR && id == (u16)payload->mAreaParam) {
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

static bool listReady45A0(reslist<cf::CfObject*>* list) {
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if ((*it)->isEventObject() && !(*it)->isReady()) {
            return false;
        }
    }
    return true;
}

// Whether every shown object of the four lists has finished loading.
bool areObjectsReady() {
    CfObjectManager::getInstance();
    if (!listReady45A0(getPcObjList())) {
        return false;
    }
    if (!listReady45A0(getEneObjList())) {
        return false;
    }
    if (!listReady45A0(getNpcObjList())) {
        return false;
    }
    if (!listReady45A0(getEffectObjList())) {
        return false;
    }
    return true;
}

// name-guess: only an inlined copy is left.
static u32 isLineBlocked(ICulling* culling, const ml::CVec3& start, const ml::CVec3& end,
                                int modeNear) {
    int mode = 2;
    if (modeNear != 0) {
        mode = 1;
    }
    return culling->isRayOccluded(start, end, mode);
}

// Whether posB is within scale of posA horizontally and within the vertical limit. The range shrinks when scenery
// blocks the line between the two points; *outDist gets the horizontal distance and *outHit whether the line is
// blocked.
u32 isInDispRange(int modeY, float scale, const ml::CVec3& posA,
                             const ml::CVec3& posB, int modeNear, int modeScale,
                             float* outDist, u8* outHit) {
    ml::CVec3 delta;
    delta = posB;
    nw4r::math::VEC3Sub(delta, delta, posA);
    if (modeScale != 0) {
        scale *= 3.0f;
    }
    // Horizontal distance only (x/z).
    *outDist = nw4r::math::FSqrt(delta.x * delta.x + delta.z * delta.z);
    float absY = ml::math::abs(delta.y);
    float yLimit = sCurEneReleaseH;
    if (modeY != 0) {
        yLimit *= 0.75f;
    }
    if (*outDist >= scale || absY >= yLimit) {
        return 0;
    }
    // The line runs one unit above both points.
    u32 hit = 0;
    CScn* scene = gmScene;
    if (scene->mCulling != nullptr) {
        hit = isLineBlocked(scene->mCulling, posB + ml::CVec3(0.0f, 1.0f, 0.0f),
                            posA + ml::CVec3(0.0f, 1.0f, 0.0f), modeNear);
    }
    if (outHit != nullptr) {
        *outHit = hit;
    }
    float rate = modeNear != 0 ? 0.5f : 0.4f;
    return *outDist < scale * (hit != 0 ? rate : 1.0f);
}

// Whether the object is an actor of the named kinds 4 to 8.
s32 isNamedEneObject(cf::CfObjectMove* obj) {
    s32 result = 0;
    if (obj != nullptr) {
        if (obj->isActor() != 0 && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            cf::CfObjectActor* container = static_cast<cf::CfObjectActor*>(obj);
            if (container->isNamed4to8()) {
                result = 1;
            }
        }
    }
    return result;
}

int isNamedEne(cf::CfObjectEne* ene) {
    return ene->isNamed4to8();
}

int isNamedKind(cf::CfObjectEne* ene, u32 val){return (ene->mNamed == val) ? 1 : 0;}

// Whether the object is hidden because only named enemies are shown at the moment. The position and the range are
// not used.
s32 isShownOnlyIfNamed(cf::CfObjectMove* obj, const ml::CVec3* pos, float range) {
    if (gEventSequenceFlags.test(EVENT_SEQ_FLAG_RUNNING)) {
        return 0;
    }
    s32 accepted;
    s32 result = 0;
    accepted = 0;
    if (obj != nullptr) {
        if (obj->isActor() != 0 && (obj->mKindFlags & cf::CfObject::KIND_ENE) != 0) {
            // Same actor downcast as isNamedEneObject.
            cf::CfObjectActor* container = static_cast<cf::CfObjectActor*>(obj);
            if (container->isNamed4to8()) {
                accepted = 1;
            }
        }
    }
    if (accepted == 0 && gflagGateMask8() != 0) {
        result = 1;
    }
    return result;
}

// Kills an enemy of the current battle that is falling: sets its HP to 0 and returns 1. name-guess
s32 killFallenEnemy(cf::CfObjectEne* obj) {
    s32 flag;
    cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
    flag = 0;
    if (obj->isDead() != 0 || (obj->mLoadFlags & cf::CfObject::LOAD_DEFEATED) != 0) {
        flag = 1;
    }
    if (flag == 0) {
        if ((obj->mKindFlags & cf::CfObject::KIND_AIRBORNE) == 0) {
            if (mgr != nullptr) {
                if (mgr->isBattleMember(obj) != 0) {
                    cf::CActParamAnimGame* anim = obj->mTarget[0];
                    s32 bit = 0;
                    if (anim != nullptr) {
                        bit = (anim->mMoveFlags >> 18) & 1;
                    }
                    if (bit != 0) {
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
    bool hasVal = mPurgeTimer != 0;
    bool lateFlag = gflagGateMask8() != 0 && cf::CfPopManager::getLoadState() >= 4;
    u32 count = 0;
    fixvector<u32, 0xE0> itBuf;
    KyoshinHeap::getMaxFreeRes();
    SortEntry* cur = buf->begin();
    while (cur != buf->end()) {
        cf::CfObject* obj = cur->mPointer;
        if (obj->testFlags(cf::CfObject::OBJ_VISIBLE)) {
            if (hasVal != 0 || count >= 8) {
                if (obj->testLoadFlags(cf::CfObject::LOAD_REQUEST) != 0) {
                    obj->requestUnload();
                }
            } else {
                if (obj->testLoadFlags(cf::CfObject::LOAD_REQUEST) == 0) {
                    obj->requestLoad();
                }
            }
            if (count == 0 && lateFlag != 0) {
                count = 8;
            }
            u32 v = obj->getResToken();
            if (v != 0) {
                u32 found = 0;
                for (u32 i = 0; i < itBuf.size(); i++) {
                    if (itBuf[i] == v) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    itBuf.push_back(v);
                    count += static_cast<cf::CfObjectMove*>(obj)->getSizeUnits();
                }
            }
        }
        cur++;
    }
}

// Picks the range at which objects of the list are shown from the global flags, then appends every object inside
// its range to the sort buffer with its weight (distance, height difference, party boosts). Models fade over the
// last two units of the range; enemies out of range are removed or marked for reload.
void CfObjectManager::collectShownObjects(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   ShownObjectList* listSrc, float speed) {
    if (list->empty()) {
        return;
    }

    ml::CVec3 basePos;
    if (anchor != nullptr) {
        basePos = *anchor->getPosVector();
    }

    float baseRange = speed + sEneReleaseR;
    float curRange = baseRange;
    cf::CfGameManager::isInBattle();

    int gFlag20 = gflagHasMask(0x20);
    int camFlag = cf::CfGameManager::testGameFlags(GAME_FLAG_REALTIME_EVENT) != 0;
    gflagNandMask(0x20);
    int waitPop = isPauseFlagSet(PAUSE_FLAG_WAIT_POP) != 0;
    int lowMemory = isPauseFlagSet(PAUSE_FLAG_LOW_MEMORY) != 0;
    int lockActive = getGimmickGlobal() != nullptr ? getGimmickGlobal()->isLockActive() : 0;
    int scaleBase = isShortRange();
    int waitNearPop = isPauseFlagSet(PAUSE_FLAG_WAIT_NEAR_POP) != 0;
    int eventRunning = cf::CfGameManager::isEventRunning();

    // After more than four frames under these flags, start the ten frame
    // countdown that drops cached resources.
    if ((waitPop && lowMemory) || (waitNearPop && gflagGateMask8() != 0)) {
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
            bool sub = false;
            if (cf::CfGameManager::isEventRunning() != 0 &&
                isPauseFlagSet(PAUSE_FLAG_WAIT_POP | PAUSE_FLAG_WAIT_NEAR_POP) != 0) {
                sub = true;
            }
            cf::CfRes::tryUpdateLowGrid(sub);
        } else {
            cf::CfRes::tryReloadLoadedEntries();
        }
    }

    if (waitPop && lowMemory) {
        curRange = 10.0f;
    } else if (scaleBase != 0) {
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
        if (obj->isRemoveRequested() != 0) {
            continue;
        }
        float range = curRange;
        float fadeRange = curRange;
        bool boosted = false;
        bool bit10Flag = false;
        bool bit40Flag = false;
        hidden = false;

        if (obj->isNpcKind() != 0 && obj->getAppearAlpha() == 0.0f) {
            hidden = true;
        }
        if (obj->isEneKind() != 0) {
            int type = static_cast<cf::CfObjectEne*>(obj)->getEneBdatColumn("ene_type").b;
            if (!waitPop) {
                fadeRange = range;
                if ((type & CfPopPoint::ENE_FAR) != 0 && !waitPop) {
                    fadeRange *= 3.0f;
                    boosted = true;
                    range = fadeRange;
                }
            }
            if ((type & CfPopPoint::ENE_ANY_DISTANCE) != 0) {
                bit10Flag = true;
            }
            if ((type & CfPopPoint::ENE_SAME_HEIGHT) != 0) {
                bit40Flag = true;
            }
        }
        if (obj->testObjectFlags(8) != 0 || obj->isEventObject() != 0) {
            obj->requestLoad();
            continue;
        }
        if (camFlag) {
            if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                obj->requestUnload();
            }
            continue;
        }
        if (anchor == nullptr) {
            continue;
        }

        bool special = bit10Flag || bit40Flag;
        float testRange = special ? baseRange : curRange;
        float dist;
        u32 inRange = isInDispRange(0, testRange, basePos, *obj->getPosVector(),
                                           obj->isEneKind(), boosted, &dist, nullptr);
        if (bit10Flag) {
            inRange = 1;
        } else if (bit40Flag) {
            float limit = sCurEneReleaseH;
            inRange = ml::math::abs(basePos.y - obj->getPosVector()->y) < limit;
        }
        if (hidden) {
            inRange = 0;
        }

        if (inRange != 0) {
            if (!obj->testFlags(cf::CfObject::OBJ_VISIBLE)) {
                if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                    obj->requestUnload();
                }
            } else if (isShownOnlyIfNamed(obj, &basePos, range) != 0) {
                obj->requestUnload();
            } else {
                if (obj->testLoadFlags(cf::CfObject::LOAD_REQUEST) == 0 && (bit10Flag || bit40Flag)) {
                    obj->requestLoad();
                }
                SortEntry rec;
                rec.mPointer = obj;
                if (bit10Flag || bit40Flag) {
                    rec.mValue = 0.1f;
                } else if (boosted) {
                    rec.mValue =
                        (dist + ml::math::abs(obj->getPosVector()->y - basePos.y)) / 3.0f;
                } else {
                    rec.mValue =
                        dist + 4.0f * ml::math::abs(obj->getPosVector()->y - basePos.y);
                }
                cf::CfObjectActor* owner = getObjectActor(obj);
                if (owner != nullptr && isNamedEne(static_cast<cf::CfObjectEne*>(owner)) != 0) {
                    rec.mValue *= 0.6f;
                    if (owner->getSizeUnits() != 0) {
                        if (owner->getSizeUnits() >= 5 &&
                            isNamedKind(static_cast<cf::CfObjectEne*>(owner), 5) != 0) {
                            rec.mValue /= 10.0f;
                        } else {
                            rec.mValue /= owner->getSizeUnits();
                        }
                    }
                }
                listSrc->push_back(rec);
            }

            // Fade the model out over the last two units of its range.
            if (obj->testObjectFlags(cf::CfObject::OBJ_FADE_IN | cf::CfObject::OBJ_FADE_OUT) == 0 && obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0 &&
                cf::CfGameManager::testGameFlags(GAME_MASK_TALK) == 0) {
                float remaining = fadeRange - dist;
                if (gFlag20 != 0 && obj->isEneKind() != 0 && obj->isReady() != 0) {
                    obj->fadeIn(20.0f);
                } else if (bit10Flag || bit40Flag) {
                    if (obj->isEneKind() != 0 && obj->getTransparency() > 0.0f) {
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
        } else if (!obj->testFlags(0x08000000) && obj->isEneKind() != 0 && inRange == 0) {
            cf::CfObjectEne* enemy = static_cast<cf::CfObjectEne*>(obj);
            int busy = 0;
            if (enemy->isDead() != 0 || enemy->isMarkedDefeated() != 0) {
                busy = 1;
            }
            if (busy != 0) {
                continue;
            }
            if (waitPop && lowMemory && isNamedEne(enemy) != 0) {
                if (obj->testLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                    if (obj->testLoadFlags(cf::CfObject::LOAD_MADE_ROOM) != 0) {
                        obj->requestLoad();
                    } else {
                        obj->requestUnload();
                        obj->addLoadFlags(cf::CfObject::LOAD_MADE_ROOM);
                    }
                }
                continue;
            }
            busy = killFallenEnemy(enemy);
            if (busy != 0) {
                continue;
            }
            if (enemy->getPopSerial() != 0) {
                if (enemy->isPartyLeader() != 0) {
                    removeObject(enemy);
                } else if (findPartyLeaderOf(enemy) == nullptr) {
                    removeObject(enemy);
                }
            } else if (busy == 0) {
                if (eventRunning != 0) {
                    removeObject(enemy);
                } else {
                    obj->requestFadeRemove();
                }
            }
        } else if (obj->isReady() != 0 || obj->isLoadRequested() != 0) {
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
    int big = isPauseFlagSet(PAUSE_FLAG_TIME_SKIP) != 0;
    int small = isPauseFlagSet(PAUSE_FLAG_CLOCK_BACK) != 0;
    if (cf::CfGameManager::isSceneStopped() == 0 || big != 0) {
        if (small == 0) {
        s32 ctx = getClockTimeOfDay();
        cf::CBattleManager::getInstance();
        reslist<cf::CfObject*>::iterator it = list->begin();
        while (it != list->end()) {
            cf::CfObjectEne* p = static_cast<cf::CfObjectEne*>(*it);
            it++;
            if (p->isRemoveRequested() == 0) {
                u8 matched = p->getEneBdatColumn("POP_TIME").b;
                if (matched != 0 && cf::CfPopManager::isPopTime(ctx, matched) == 0 &&
                    p->hasActorStatus(cf::ACTOR_STATE_OUT_OF_BATTLE) != 0) {
                    p->setColiEnabled(0);
                    if (big != 0) {
                        p->requestRemove();
                    } else {
                        p->requestFadeRemove();
                    }
                }
            }
        }
        }
    }
}

// Work out the range objects are shown in for the position of the player.
void CfObjectManager::updateDispRange(cf::CfObjectMove* player) {
    if (player == nullptr) return;
    if (cf::CfGameManager::isSceneStopped() != 0) return;
    if (gflagHasMask(2) == 0) {
    removeByPopTime(&mEneList);
    }
    if (gmShortRangeTimer > 0.0f) {
        float dt = getPlayClockRate();
        gmShortRangeTimer -= dt;
        if (gmShortRangeTimer < 0.0f) {
            gmShortRangeTimer = 0.0f;
        }
    }
    int result = 0;
    cf::CBattleManager* battle;
    if (cf::CfGameManager::isEventRunning() == 0 && (battle = cf::CBattleManager::getInstance()) != nullptr) {
        result = battle->getChain()->isActive();
    }
    if (result == 0) {
        ShownObjectList buf;
        collectShownObjects(player, &mEneList,
                      &buf, sCurEneDispR);
        collectShownObjects(player, &mNpcList,
                      &buf, sNpcReleaseR);
        loadNearestObjects(&buf);
    }
}

// Hide the objects of one kind around a target (script command setDispOffArea).
void CfObjectManager::setDispOffArea(cf::CfObject* target, int flag, float value) {
    if (flag) {
        mDispOffId = target->getObjectId();
        mDispOffDistance = value;
    } else {
        mDispOffId = 0;
        mDispOffDistance = 0.0f;
        hideInArea(nullptr, &mEneList, flag, 0.0f);
        hideInArea(nullptr, &mNpcList, flag, 0.0f);
    }
    gflagSetOrClear(4, flag);
}

// Fades the objects of a list out while the target is near them, and in again afterwards.
void CfObjectManager::hideInArea(cf::CfObject* partner,
                              reslist<cf::CfObject*>* list, int flag, float limit) {
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* obj = *it;
        it++;
        if (obj->isEventObject() == 0 && cf::CfGameManager::testGameFlags(GAME_FLAG_TALK_EVENT) == 0) {
            bool apply = true;
            if (flag == 0) {
                // Level gate: only boost objects above the zero level.
                if (obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0 && obj->getAppearAlpha() > 0.0f) {
                    static_cast<cf::CfObjectMove*>(obj)->fadeIn(20.0f);
                } else {
                    apply = false;
                }
            } else if (partner != nullptr) {
                ml::CVec3 delta = *partner->getPosVector() - *obj->getPosVector();
                float dist = delta.getLengthXZ();
                if (dist < limit) {
                    apply = false;
                    if (obj->testObjectFlags(cf::CfObject::OBJ_FADE_IN | cf::CfObject::OBJ_FADE_OUT) == 0 && obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0) {
                        float gap = limit - dist;
                        if (gap <= 2.0f) {
                            // Inside the range ramp: fade volume down from one.
                            float fade = 0.5f * (2.0f - gap);
                            if (fade < 0.0f) {
                                fade = 0.0f;
                            }
                            obj->setTransparency(1.0f - fade);
                        } else if (obj->getTransparency() < 1.0f) {
                            obj->setTransparency(1.0f);
                        }
                    }
                }
            }
            static_cast<cf::CfObjectMove*>(obj)->setColiEnabled(apply);
        }
    }
}

// Apply the hidden area to its list, or end it when the target is gone.
void CfObjectManager::updateDispOffArea() {
    if (gflagHasMask(4) == 0) return;
    if (cf::CfGameManager::isSceneStopped() != 0) return;
    cf::CfGameManager::setPartyPointsEnabled(0);
    cf::CfObject* partner = findObjectById(mDispOffId);
    float limit = mDispOffDistance;
    if (partner != nullptr) {
        hideInArea(partner, &mEneList, 1, limit);
        hideInArea(partner, &mNpcList, 1, limit);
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

// Remove every treasure box and forget the saved ones (script command clearTbox).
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
    if (item->isRemoveRequested() != 0) {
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
    bool valid = false;
    if (result != nullptr && result->isRemoveRequested() == 0) {
        valid = true;
    }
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
    reslist<cf::TboxInfo>* obj = getTboxInfoList();
    obj->destroy();
    obj->reserve(cf::CfRes::getAllocHandle(), 0x14);
}

// Forget the stored data of a treasure box.
void removeTboxInfo(cf::CfObject* obj) {
    if (obj == nullptr) {
        return;
    }
    CfObjectManager* singleton = getInstance();
    for (reslist<cf::TboxInfo>::iterator it = singleton->mTboxInfoList.begin(); it != singleton->mTboxInfoList.end();) {
        if ((*it).mObjectId == obj->getObjectId()) {
            singleton->mTboxInfoList.erase(it);
            return;
        } else {
            it++;
        }
    }
}

// Create the stored treasure boxes of the current area again.
void createAreaTboxes() {
    CfObjectManager* ctx = getInstance();
    u16 langA = gmGetMapId();
    u16 langB = gmGetAreaId();
    for (reslist<cf::TboxInfo>::iterator it = ctx->mTboxInfoList.begin(); it != ctx->mTboxInfoList.end(); it++) {
        // Each failed guard continues to the iterator advance.
        if ((*it).mObjectId != 0) {
            continue;
        }
        if (langA != (*it).mMapId) {
            continue;
        }
        if (langB != (*it).mAreaId) {
            continue;
        }
        cf::TboxInfo* nVol = &*it;
        cf::TboxInfo* nPos = &*it;
        cf::TboxInfo* nRow = &*it;
        cf::TboxInfo* nTag = &*it;
        cf::CfObjectTbox* obj = gmCreateTbox(nTag->mTag, nRow->mRow, &nPos->mPos, nVol->mRotY);
        // The original does not test for null.
        obj->setPos(&(*it).mPos);
        obj->setRotY((*it).mRotY);
        obj->setObjScale(1.5f);
        obj->setLoadFlags(cf::CfObject::LOAD_SHOW_WHEN_LOADED, 1);
        obj->fadeIn(20.0f);
        (*it).mObjectId = obj->getObjectId();
    }
}

// With 20 or more stored treasure boxes, remove the oldest one.
void removeOldestTbox() {
    CfObjectManager* ctx = getInstance();
    if (ctx->mTboxInfoList.size() < 0x14) {
        return;
    }
    reslist<cf::TboxInfo>::iterator it = ctx->mTboxInfoList.begin();
    if ((*it).mObjectId != 0) {
        cf::CfObject* hit = findObjectById((*it).mObjectId);
        if (hit != nullptr) {
            gmRemoveObject(hit);
        }
    }
    ctx->mTboxInfoList.erase(it);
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

// Release the resource of every enemy and NPC with this resource number.
void releaseResBySerial(s32 serial) {
    if (serial < 0) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        reslist<cf::CfObject*>* list = i != 0 ? getNpcObjList() : getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
            cf::CfObjectMove* object = static_cast<cf::CfObjectMove*>(*it);
            if (serial == object->getResEntrySerial()) {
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

// Finds the nearest object of the area that fits the request and sets the event flags and award counters.
s32 CfObjectManager::updateAreas(cf::CfObjectMove* player) {
    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    bool inArea = false;
    bool preloading = false;
    bool eventPreload = false;
    bool inAttrArea = false;
    bool inTown = false;
    bool onLandmark = false;

    bool realtimeEvent = gmTestGameFlags(GAME_MASK_REALTIME_EVENT);
    bool eventStarted = gmTestGameFlags(GAME_FLAG_EVENT_STARTED);
    bool eligible = (gmGameFlags & GAME_FLAG_EVENT) != 0 || eventStarted || realtimeEvent;
    bool wasInTown = cf::CfGameManager::testGameFlagBit(6);
    bool gateBits = (gmGameFlags & (GAME_FLAG_MAP_JUMP | GAME_FLAG_GIMMICK_JUMP)) != 0;

    u32 sceneActive = gm->isFadeOutDone();
    u32 readyForInput = gm->isFadeInDone();

    if (player == nullptr || !player->isReady()) {
        return 0;
    }
    if ((gmGameFlags & GAME_FLAG_FIELD_READY) == 0) {
        return 0;
    }
    if (gateBits) {
        return 0;
    }

    int count = 0;
    reslist<cf::CfObject*>* list = getAreaObjList();
    reslist<cf::CfObject*>::iterator node = list->begin();
    ml::CVec3 accum;
    accum.setZero();
    bool chainActive = false;

    // A running chain attack suppresses acquisition candidates.
    if (cf::CBattleManager::getInstance() != nullptr) {
        chainActive = cf::CBattleManager::getInstance()->isChainActive();
    }

    cf::CfObjectActor* rec = getObjectActor(player);
    s32 statusObj = rec != nullptr ? rec->hasActorStatus(cf::ACTOR_STATE_IN_BATTLE) : 0;

    u32 inEventRange = cf::CfGameManager::isLeaderFree(0);
    float minDistSq = 1e+07f;
    bool found = false;
    cf::CfObjectColl* bestObj = nullptr;

    while (node != list->end()) {
        cf::CfObjectColl* item = static_cast<cf::CfObjectColl*>(*node);
        if ((item->mKindFlags & cf::CfObject::KIND_POINT) == 0) {
            ml::CVec3 pos = *item->getPosVector();
            bool keep = true;
            if (item->mAreaType == cf::CfObjectColl::AREA_LANDMARK && inEventRange == 0) {
                keep = false;
            } else if (item->mAreaType == cf::CfObjectColl::AREA_ATTR) {
                keep = false;
                if ((u16)item->mAreaParam == 1) {
                    if (item->hitTest(player, nullptr, 0.0f)) {
                        minDistSq = 0.0f;
                        bestObj = item;
                        found = true;
                        inAttrArea = true;
                    } else if (statusObj == 0 && item->hitTest(player, nullptr, 75.0f)) {
                        float d = lenXZSq(*player->getPosVector() - *item->getPosVector());
                        if (d < minDistSq) {
                            minDistSq = d;
                            bestObj = item;
                        }
                        if (statusObj == 0 && item->hitTest(player, nullptr, 10.0f)) {
                            if (!eligible && readyForInput != 0) {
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
            int ab = item->hitTest(player, nullptr, 0.0f);
            if (keep && ab != 0) {
                inArea = true;
                u32 areaParam = item->mAreaParam;
                if (item->mAreaType == cf::CfObjectColl::AREA_TOWN) {
                    if (!eligible) {
                        cf::CfGameManager::startAreaScript(
                            item->mNames[0].c_str(), item->mNames[1].c_str(), item->mObjectId);
                    }
                    inTown = true;
                }
                s32 ty = item->mAreaType;
                if (ty == cf::CfObjectColl::AREA_LANDMARK && !eligible && sceneActive == 0 && inEventRange != 0 && !found) {
                    if (!item->isFlagSet(cf::CfObject::OBJ_AREA_ENTERED)) {
                        item->mObjectFlags |= cf::CfObject::OBJ_AREA_ENTERED;
                        if ((item->mAreaFlags & (cf::CfObjectColl::AREA_FOUND_LANDMARK | cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                            setGameFlag(FLAG_LAST_LANDMARK, item->mAreaParam >> 16);
                        }
                        if (item->isLandmarkFound() != 0) {
                            CUIWindowManager::createLandTelop(item->mAreaParam >> 16, 1);
                        } else {
                            item->setLandmarkFound(1);
                            if ((item->mAreaFlags & (cf::CfObjectColl::AREA_FOUND_LANDMARK | cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                                u32 n = cf::CfGameManager::getAwardCount(0x61) + 1;
                                cf::CfGameManager::setAwardCount(0x61, n);
                                if (n == 1) {
                                    cf::CfGameManager::queueAward(0x61);
                                } else if (n == 0xa) {
                                    cf::CfGameManager::queueAward(0x62);
                                } else if (n == 0x28) {
                                    cf::CfGameManager::queueAward(0x63);
                                } else if (n == 0x50) {
                                    cf::CfGameManager::queueAward(0x64);
                                } else if (n == 0x96) {
                                    cf::CfGameManager::queueAward(0x65);
                                }
                            }
                            if ((item->mAreaFlags & cf::CfObjectColl::AREA_FOUND_LOCATION) != 0) {
                                u32 n = cf::CfGameManager::getAwardCount(0x66) + 1;
                                cf::CfGameManager::setAwardCount(0x66, n);
                                if (n == 1) {
                                    cf::CfGameManager::queueAward(0x66);
                                } else if (n == 6) {
                                    cf::CfGameManager::queueAward(0x67);
                                } else if (n == 0xc) {
                                    cf::CfGameManager::queueAward(0x68);
                                }
                            }
                        }
                    }
                    onLandmark = true;
                    cf::CfGameManager::setLastLandmarkId(item->mAreaParam >> 16);
                } else if (areaParam != 0) {
                    u32 lo = Tok_GetParam1(areaParam);
                    u32 hi = Tok_GetParam2(areaParam);
                    u32 id = Tok_GetParam3(areaParam);
                    if (ty == cf::CfObjectColl::AREA_EVENT) {
                        cf::CfGameManager::preloadEvent(lo, hi, id);
                        eventPreload = true;
                    } else if (ty == cf::CfObjectColl::AREA_MAP_PRELOAD && !realtimeEvent && !eventStarted) {
                        if (!gmGameFlags.test(GAME_FLAG_EVENT_SEQUENCE) && !eventPreload && !inAttrArea &&
                            !gmGameFlags.test(GAME_FLAG_EVENT_PRELOADED)) {
                            cf::CfRes::runUpdatePipeline();
                            cf::CfGameManager::preloadMap(lo, hi, 0);
                            preloading = true;
                        }
                    } else if (ty == cf::CfObjectColl::AREA_MAP_JUMP && !realtimeEvent && !eventStarted) {
                        ml::CVec3 out30 = item->getLerpPos();
                        cf::CfGameManager::jumpMapFromField(lo, hi, &out30, item->mNames[0].c_str(),
                                                            item->mJumpYaw);
                    } else if (ty == cf::CfObjectColl::AREA_WARP && !realtimeEvent && !eventStarted) {
                        if (!isTboxInArea(item) && (gmGameFlags & GAME_FLAG_TBOX_OPENING) == 0) {
                            ml::CVec3 out24 = item->getLerpPos();
                            float fv = item->mJumpYaw;
                            cf::CfGameManager::jumpMapWithEffect(
                                lo, hi, &out24, item->mNames[0].c_str(), item->mEffectOut,
                                item->mSoundOut, item->mEffectIn, item->mSoundIn, fv);
                        }
                    }
                } else {
                    if ((item->mObjectFlags & cf::CfObject::OBJ_AREA_PUSHES) != 0) {
                        count++;
                        accum += pos;
                    }
                }
            } else {
                if (item->mAreaType == cf::CfObjectColl::AREA_LANDMARK && ab == 0) {
                    item->mObjectFlags &= ~cf::CfObject::OBJ_AREA_ENTERED;
                }
            }
        }
        ++node;
    }

    if (count > 0) {
        // Move the acquirer to the centroid of the flagged objects.
        accum /= (float)count;
        player->warp(&accum);
    }

    bool fired = false;
    if (!preloading && !eligible && readyForInput != 0 && bestObj != nullptr) {
        gm->preloadPartyModels();
        fired = true;
    }
    if (!fired) {
        gmPauseFlags &= ~PAUSE_FLAG_PARTY_PRELOADED;
    }
    if (!onLandmark && !eligible && sceneActive == 0) {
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
    return inArea;
}

// Outside of battles every party member gets status 0x35 and is revived when he is dead.
void refreshPartyStatus() {
    if (cf::CfGameManager::isSceneStopped() != 0 || cf::CfGameManager::isInBattle() != 0) {
        return;
    }
    cf::CtrlObjectParamPartyIds* ids = &cf::CtrlObjectParamWork::getSlots()->ids;
    float threshold = 0.0f;
    for (int i = 0; i < 6; i++) {
        s32 slotVal = ids->arr2[i];
        if (0 >= slotVal) continue;
        if (13 < slotVal) continue;
        cf::CtrlObjectParamEntry* chr = cf::CtrlObjectParamWork::getCharEntry((u16)slotVal);
        u32 src = *chr->mParam.mObjectState->getObjState();
        if (testActorStatus(&chr->mParam, &src, cf::ACTOR_STATE_DEFEATED) != 0 || chr->mParam.getHp() <= threshold) {
            chr->mParam.revive(1);
            chr->mParam.clearRecasts();
            chr->mParam.clearTimedStatuses();
        } else if (chr->mParam.isStatusActive(cf::BATTLE_STATUS_NATURAL_RECOVERY) == 0) {
            chr->mParam.enterStatusId(cf::BATTLE_STATUS_NATURAL_RECOVERY);
        }
        chr->mParam.updateTick(1, cf::CfRes::getScene()->getFrameDelta());
    }
}

// Updates all objects, then removes those that asked for it.
void CfObjectManager::updateObjects(cf::CfObjectMove* player, int other) {
    updateDispRange(player);
    updateDispOffArea();
    cf::CfRes::getScene()->findCamera(-1);
    s32 gmActive = cf::CfGameManager::isMapReady();
    maybeNullThenFlag(0);
    reslist<cf::CfObject*>::iterator it;
    ResInfoTable* instField = cf::CfRes::getTable();
    if (instField != nullptr) {
        instField->initHighGrid();
    }

    it = mObjList.begin();
    while (it != mObjList.end()) {
        reslist<cf::CfObject*>::iterator prev = it;
        cf::CfObject* data = *it;
        ++it;
        u32 key = 0;
        if (it != mObjList.end()) {
            key = (*it)->mObjectId;
        }

        if ((data->mKindFlags & cf::CfObject::KIND_MAP) != 0 || gmActive != 0) {
            u32 objectFlags = data->mObjectFlags;
            if ((objectFlags & cf::CfObject::OBJ_REMOVE) == 0) {
                if ((data->mKindFlags & cf::CfObject::KIND_ENE) == 0 || other == 0) {
                    data->update();
                    // The next object no longer exists: goes back one entry.
                    if (key != 0 && findObject((int)key) == nullptr) {
                        it = ++prev;
                    }
                }
            } else if ((objectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
                if ((data->mKindFlags & cf::CfObject::KIND_TBOX) != 0 && static_cast<cf::CfObjectMove*>(data)->mTarget[0] != nullptr) {
                    static_cast<cf::CfObjectMove*>(data)->mTarget[0]->tickAnimFrame();
                }
                data->updateFade();
            }
        }

        if ((data->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
            cf::CfObjectMove* sub = getMoveObject(data);
            if (sub != nullptr && sub->mModel != nullptr) {
                if ((sub->mObjectFlags & cf::CfObject::OBJ_FADE_OUT) == 0) {
                    if (sub->getTransparency() >= 1.0f) {
                        data->mObjectFlags &= ~cf::CfObject::OBJ_FADE_REMOVE;
                    } else {
                        sub->fadeOut(20.0f);
                    }
                }
            } else {
                data->mObjectFlags &= ~cf::CfObject::OBJ_FADE_REMOVE;
            }
        } else if ((data->mObjectFlags & cf::CfObject::OBJ_REMOVE) != 0) {
            // Notify every queued factory event about this object, then remove it.
            for (reslist<cf::IFactoryEvent*>::iterator q = mFactoryEvents.begin(); q != mFactoryEvents.end(); ++q) {
                (*q)->FactoryEvent2(data);
            }
            removeObject(data);
        }
    }

    refreshPartyStatus();
    if (gflagGateMask8()) {
        maybeNullThenFlag(1);
    }
    cf::CfObject* probe = firstMapObject();
    if (probe != nullptr) {
        if (probe->isReady()) {
            updateAreas(player);
        }
    }
    updateManagers();
    if (probe != nullptr) {
        static_cast<cf::CfObjectMap*>(probe)->refreshRegion();
    }
    if (instField != nullptr) {
        if (cf::CfGameManager::isSceneStopped() == 0 &&
            (gmPauseFlags & PAUSE_FLAG_TIME_SKIP) == 0) {
            instField->tickIfFlagged();
        }
    }
    // Count nodes in the BEC list head (sentinel-terminated circular chain).
    sBecListNodeCount = mEffectList.size();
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
int isLiveObject(cf::CfObject* obj) {
    CfObjectManager* inst = CfObjectManager::getInstance();

    // Aligned, and inside MEM1 or MEM2.
    u32 a = (u32)obj;
    if ((a & 3) != 0 || 0x80000000 > a || 0x93800000 <= a) {
        return 0;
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
int isPopReady() {
    if ((gmGameFlags & GAME_FLAG_EVENT) != 0) {
        cf::CfRes::tryUpdateFlaggedGrid();
    }
    if ((gmPauseFlags & PAUSE_FLAG_WAIT_POP) != 0 && gflagGateMask8() != 0) {
        return 0;
    }
    CfObjectManager* inst = CfObjectManager::getInstance();
    if (inst->mPopManager != nullptr) {
        inst->mPopManager->update(sCurEneDispR);
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    float threshold = 0.0f;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getObjectEne(*it);
        if (obj == nullptr) {
            continue;
        }
        if (((obj->mObjectFlags & cf::CfObject::OBJ_REMOVE) != 0) || ((obj->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0)) {
            continue;
        }
        if (obj->isReady() != 0) {
            continue;
        }
        if (!obj->isNamed4to8()) {
            // Not in battle: movable, idle and without a target.
            if ((obj->mLoadFlags & cf::CfObject::LOAD_UNLOAD) != 0 || (obj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) == 0 || (obj->mLoadFlags & cf::CfObject::LOAD_REQUEST) == 0 || obj->isVisible() != 0) {
                continue;
            }
            if (obj->mTarget[0] != nullptr) {
                continue;
            }
        } else {
            if (obj->isModelLoaded() != 0) {
                continue;
            }
            if (obj->isVisible() != 0 && threshold == obj->getTransparency()) {
                continue;
            }
        }
        return 0;
    }
    // Retry-counter bump: success (1) when saturated, otherwise bump and fail.
    int ret = 1;
    u16 cnt = inst->mPopReadyWait;
    if (cnt < 2) {
        inst->mPopReadyWait = cnt + 1;
        ret = 0;
    }
    return ret;
}

s32 isNearPopReady() {
    s32 mgr = gflagGateMask8();
    CfObjectManager* inst = CfObjectManager::getInstance();
    // Loading may be skipped without room for a file.
    if ((gmPauseFlags & PAUSE_FLAG_LOW_MEMORY) != 0 && mgr == 0 && inst->mPurgeTimer == 0) {
        return 1;
    }
    float dt = getPlayClockRate();
    sPopWaitTime += dt;
    if (sPopWaitTime > 180.0f) {
        return 1;
    }
    if (inst->mPopManager != nullptr) {
        inst->mPopManager->update(sCurEneDispR);
    }
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    reslist<cf::CfObject*>* list = getEneObjList();
    s32 processed = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getObjectEne(*it);
        if (obj != nullptr) {
            processed++;
            u32 objectFlags = obj->mObjectFlags;
            // Objects about to be removed do not count.
            if ((objectFlags & cf::CfObject::OBJ_REMOVE) == 0 && (objectFlags & cf::CfObject::OBJ_FADE_REMOVE) == 0 &&
                obj->isReady() == 0) {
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
                        return 0;
                    }
                } else if (obj->isModelLoaded() == 0 &&
                           (obj->mLoadFlags & cf::CfObject::LOAD_UNLOAD) == 0 &&
                           (obj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) != 0 &&
                           (obj->mLoadFlags & cf::CfObject::LOAD_REQUEST) != 0 &&
                           obj->isVisible() == 0 && obj->mTarget[0] == nullptr &&
                           processed < 4) {
                    // Only the first three enemies are waited for.
                    return 0;
                }
            }
        }
    }
    return 1;
}

#pragma dont_inline on  // noinline-ok: see allocFactoryPool

// Forwarders to the manager.
void gmInitManager() { getInstance()->initManager(); }

void gmTermManager() {
    getInstance()->termManager();
}

void gmUpdateObjects(cf::CfObjectMove* player, int flag) {
    CfObjectManager* obj = getInstance();
    obj->updateObjects(player, flag);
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

void gmRemoveAttrAreas(u32 type) {
    getInstance()->removeAttrAreas(type);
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

cf::CfObjectMap* gmCreateMap(u32 first, u32 second) {
    return gmCreateMapFromToken(packToken08(first, second));
}

cf::CfObjectColl* gmCreateAttrArea() {
    return static_cast<cf::CfObjectColl*>(getInstance()->createObject(cf::CfObject::KIND_ATTR, nullptr, nullptr));
}

// Create a treasure box. The tag is its rank, the row selects its contents.
cf::CfObjectTbox* gmCreateTbox(u32 tag, u32 row, const ml::CVec3* pos, float angle) {
    u32 resA = packFourFields(6, 0x53, 0, tag);
    u32 resB = packFourFields(0xa, 0x53, 0, tag);
    CfSpawnRecord rec;
    rec.clear();
    rec.setHeadRes(resA);
    rec.setMotionRes(resB);
    CfObjectManager* inst = getInstance();
    cf::CfObjectTbox* obj = static_cast<cf::CfObjectTbox*>(inst->createObject(cf::CfObject::KIND_TBOX, &rec, nullptr));
    if (obj != nullptr) {
        obj->setTboxTag(tag);
        u16 w = gmGetAreaId();
        u16 v = gmGetMapId();
        obj->setTboxArea(v, w);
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
    u32 idx = getTagKind(record->getHeadRes());
    u32 mask = 0;
    switch (idx) {
    case RES_KIND_MODEL_PC:  mask = cf::CfObject::KIND_PC; break;
    case RES_KIND_MODEL_NPC:  mask = cf::CfObject::KIND_NPC; break;
    case RES_KIND_MODEL_ENE:  mask = cf::CfObject::KIND_ENE; break;
    case RES_KIND_MODEL_OBJ:  mask = cf::CfObject::KIND_OBJ; break;
    case 12: mask = cf::CfObject::KIND_MAP_EFFECT | cf::CfObject::KIND_EFFECT; break;
    case 14: mask = cf::CfObject::KIND_COMMON_EFFECT | cf::CfObject::KIND_EFFECT; break;
    case RES_KIND_EFFECT_PC:
    case RES_KIND_EFFECT_ENE:
    case RES_KIND_EFFECT_NPC: mask = cf::CfObject::KIND_CHARA_EFFECT | cf::CfObject::KIND_EFFECT; break;
    }
    return getInstance()->createObject(mask, record, impl);
}

// Same from two resource tokens.
cf::CfObject* gmCreateObjectFromTokens(u32 resA, u32 resB, cf::CfObjectImpl* impl) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setHeadRes(resA);
    rec.setMotionRes(resB);
    return gmCreateObject(&rec, impl);
}

// Turn the red monochrome display of every model on or off.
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
u32 isInRangeLowY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit) {
    return isInDispRange(1, scale, *posA, *posB, modeNear, modeScale, outDist, outHit);
}

// Range test with the full vertical limit.
u32 isInRangeFullY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit) {
    return isInDispRange(0, scale, *posA, *posB, modeNear, modeScale, outDist, outHit);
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
