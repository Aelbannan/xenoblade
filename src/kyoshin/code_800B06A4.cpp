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
#include "kyoshin/code_800AA008_Tok.hpp"
#include "kyoshin/cf/object/CfObjectColl.hpp"
#include "kyoshin/cf/object/CfObjectEff.hpp"
#include "kyoshin/cf/object/CfObjectModel.hpp"
#include "libs/monolib/src/scn/CScnItemModelNw4r.hpp"
#include "kyoshin/cf/object/CfObjectMap.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/IUIWindow.hpp"
#include "monolib/effect/code_804CC2B8.hpp"

#include "kyoshin/cf/CfMapItemManager.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"
#include "kyoshin/code_800B06A4.hpp"
#include "kyoshin/cf/CfTFile.hpp"
#include "kyoshin/cf/CfScript.hpp"
#include "kyoshin/cf/CfCamEventApi.hpp"
#include "kyoshin/cf/object/CfObjectObj.hpp"
#include "kyoshin/cf/object/CfObjectTbox.hpp"
#include "kyoshin/cf/object/CfObjectNpc.hpp"
#include "kyoshin/cf/object/CfObjectPc.hpp"
#include <string.h>
#include <math.h>
#include <new>
#include "monolib/util/MemManager.hpp"
#include "kyoshin/cfsys/CfObjectImpl.hpp"  // cf::CfObjectImplTbox (gmCreateTbox)
#include "monolib/math/MathConstants.hpp"
#include "kyoshin/cf/CfObjectEnumList.hpp"
#include "kyoshin/CfEnumListHolder.hpp"
#include "kyoshin/cf/CfSoundMan.hpp"
#include <kyoshin/cf/CfGameManager.hpp>
#include "kyoshin/cf/object/CBattleState.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/cf/object/CfObjectEne.hpp"

int CfRes_acquireSlot(int id, int incRef, int incCount);

// Forward declarations for callees used by my targets
#include "kyoshin/cf/CfMapMineManager.hpp"  // cf::CfMapMineManager (ScanPoints, ctor/dtor)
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

// Set the range enemies are shown in and its square. Retail converts to double and back.
void setMapDispRange(float a) {
    double d = (double)a;
    float sq = (float)d;
    sNpcReleaseR = a;
    sq = sq * sq;
    sCurEneDispR = a;
    sCurEneDispRSq = sq;
    sCurEneReleaseH = sEneReleaseH;
    sCurNpcReleaseRSq = sq;
}

extern const float gmShortRangeTime = 180.0f;

void loadMapDispRange() {
    BdatHeader* tbl = ::cf::CfBdat::spFldMapListFileData;
    int row = gCurFldMapRow;
    sEneDispR = getBdatStringColumnValue(tbl, "ene_disp_r", row).b;
    sEneReleaseH = getBdatStringColumnValue(tbl, "ene_release_h", row).b;
    sEneReleaseR = getBdatStringColumnValue(tbl, "ene_release_r", row).b;
    sNpcReleaseR = getBdatStringColumnValue(tbl, "npc_release_r", row).b;

    // Read back from the globals at every use, as in retail.
    sCurEneDispR = sEneDispR;
    sCurEneDispRSq = sEneDispR * sEneDispR;
    sCurEneReleaseH = sEneReleaseH;
    sCurNpcReleaseRSq = sNpcReleaseR * sNpcReleaseR;
}

// Function-local singleton: the guard/__register_global_object sequence is
// the compiler's static-local init, inlined into every direct user.
inline UnkClass_805764CC* UnkClass_805764CC::getInstance() {
    static UnkClass_805764CC instance;
    return &instance;
}

// The only object manager.
UnkClass_805764CC* getInstance() {
    return UnkClass_805764CC::getInstance();
}

// Four stretches of this file are compiled with inlining off. Retail calls every inline and
// template function out of line in them, and never inlines their own small functions into the rest
// of the file; outside them the same functions are inlined, ordinary ones too (listReady45A0).
#pragma dont_inline on  // noinline-ok: see the comment above

void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count) {
    list->reserve(CfRes_getAllocHandle(), count);
}

// Members are constructed in declaration order.
UnkClass_805764CC::UnkClass_805764CC()
    : mPartsChangeMan(0), mMapItemManager(nullptr), mValueItemManager(nullptr), mMapMineManager(0) {
    mGimmickGlobal = 0;
    mHikariItemManager = 0;
    mLowMemoryFrames = 0;
    mPopReadyWait = 0;
    mPurgeTimer = 0;
    gEventSequenceFlags.clear();
}

UnkClass_805764CC::~UnkClass_805764CC() {
}

void UnkClass_805764CC::ensureFactoryPool() {
    if (mFactoryEvents.capacity() == 0) {
        mFactoryEvents.reserve(CfRes_getAllocHandle(), 4);
    }
}

// Allocate the lists and create the managers for items, mines and enemy groups, then tell every registered
// listener.
void UnkClass_805764CC::initManager() {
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
    mTboxInfoList.reserve(CfRes_getAllocHandle(), 0x14);
    mObjectsById.clear();

    mPartsChangeMan = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CPartsChangeMan;
    mMapItemManager = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfMapItemManager;
    mValueItemManager = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfValueItemManager;
    mGimmickGlobal = new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) CGimmickGlobal;

    mHikariItemManager =
        new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfHikariItemManager;

    mMapMineManager =
        new ((mtl::ALLOC_HANDLE)CfRes_getAllocHandle()) cf::CfMapMineManager;

    mPopReadyWait = 0;
    mPurgeTimer = 0;
    mLowMemoryFrames = 0;
    sBecListNodeCount = 0;
    resetObjectSerial(this);
    CfRes_initResEntries(-1);
    CfRes_initTblEntries(-1);
    gflag_setBits(1);
    ensureFactoryPool();

    // Drain the IFactoryEvent queue, invoking FactoryEvent3 on each entry.
    for (reslist<cf::IFactoryEvent*>::iterator it = mFactoryEvents.begin();
         it != mFactoryEvents.end(); ++it) {
        (*it)->FactoryEvent3();
    }
}

// Tail-calls reslist<cf::CfObject*>::destroy(), which MWCC emits right after
// this first caller.
void factoryListDtor(reslist<cf::CfObject*>* list) { list->destroy(); }

// Undo initManager: delete the managers, remove all objects, free the lists and tell every listener.
void UnkClass_805764CC::termManager() {
    if (mMapMineManager != 0) {
        delete mMapMineManager;
        mMapMineManager = 0;
    }
    if (mValueItemManager != nullptr) {
        delete mValueItemManager;
        mValueItemManager = nullptr;
    }
    if (mMapItemManager != nullptr) {
        delete mMapItemManager;
        mMapItemManager = nullptr;
    }
    if (mPartsChangeMan != 0) {
        delete mPartsChangeMan;
        mPartsChangeMan = 0;
    }
    if (mGimmickGlobal != 0) {
        delete mGimmickGlobal;
        mGimmickGlobal = 0;
    }
    if (mHikariItemManager != 0) {
        delete mHikariItemManager;
        mHikariItemManager = 0;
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

    // Destroy every reslist in reverse construction order.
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
void UnkClass_805764CC::removeAllObjects() {
    // Written as the subtraction retail has.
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

void UnkClass_805764CC::clearTbox() {
    clearTboxInfoList();
    removeByKind(0x100);
}

// Reset the display range and the managers.
void UnkClass_805764CC::resetManagers() {
    // const decl lets MWCC hoist the sdata2 load above the frame stores.
    sPopWaitTime = 0.0f;
    if (mPartsChangeMan != 0) {
        mPartsChangeMan->DispatchChangeList();
    }
    if (mMapItemManager != nullptr) {
        mMapItemManager->clearMapItems();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->clearMapItems();
    }
    if (mGimmickGlobal != 0) {
        mGimmickGlobal->teardownAll();
    }
    if (mHikariItemManager != 0) {
        hikariResetManagerRecords(mHikariItemManager);
    }
    if (mMapMineManager != 0) {
        mMapMineManager->ReleasePoints();
    }
}

// Set or clear event sequence flag 8, never while flag 0x40 is set.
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
    UnkClass_805764CC* obj = getInstance();
    if (obj->mMapItemManager != nullptr) {
        obj->mMapItemManager->setItemEnable(enable);
    }
    if (obj->mValueItemManager != nullptr) {
        obj->mValueItemManager->setItemEnable(enable);
    }
}

void CPartsChange_SetLoadFlag(int arg);
// Once per frame: load the enemy groups again when resources or the scene ask for it, otherwise update the
// managers for gimmicks, items, mines and enemy groups.
void UnkClass_805764CC::updateManagers() {
    cf::CfObjectMap* mgrObj = cf::CfGameManager::getMap();
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    if (CfRes_checkFlags_2000400()) {
        CPartsChange_SetLoadFlag(1);
        cf::CfGameManager::disableGameFlag(0x80000000);
        mPopReadyWait = 0;
        return;
    }
    if (mgrObj == 0 || player == 0 || !mgrObj->isReady() || !player->isReady()) {
        mPopReadyWait = 0;
        return;
    }
    if (cf::CfGameManager::isSceneLoading() != 0) {
        return;
    }
    if (testResInfoFlag(0x04000000)) {
        return;
    }
    updateGimmickGlobal();
    if (cf::CfGameManager::getE24Bit18()) {
        CPartsChange_SetLoadFlag(1);
        cf::CfGameManager::disableGameFlag(0x80000000);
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
void UnkClass_805764CC::addPopId(u32 id){if (mPartsChangeMan){mPartsChangeMan->InitChangeRecord(id);}}

// Choose the sheet with the enemy groups; a null name clears it.
void gmSetPopSheet(const char* name) {
    UnkClass_805764CC* obj = getInstance();
    obj->resetManagers();
    if (name != 0) {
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
    UnkClass_805764CC* obj = getInstance();
    if (gflagHasMask(2) == 0) {
        obj->resetManagers();
        obj->loadPopTable();
    }
    obj->createMapItems();
    obj->scanMapMines();
    obj->createGimmicks();
}

void UnkClass_805764CC::loadPopTable(){if (mPartsChangeMan){mPartsChangeMan->LoadBdatTables();}}

void UnkClass_805764CC::removePopEnemies(){if (mPartsChangeMan){mPartsChangeMan->FlushChangeList();}}

// Let the enemy groups that wait appear.
void UnkClass_805764CC::updatePopEnemies() {
    if (mPartsChangeMan == 0) return;
    mPartsChangeMan->UpdatePartyState(sCurEneDispR);
}

// Create the items lying on the map.
void UnkClass_805764CC::createMapItems() {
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
void UnkClass_805764CC::pickUpMapItems() {
    if (mMapItemManager != nullptr) {
        mMapItemManager->tryPickupMapItem();
    }
    if (mValueItemManager != nullptr) {
        mValueItemManager->tryPickupMapItem();
    }
    if (mHikariItemManager != 0) {
        hikariSetFlagBit1(mHikariItemManager);
    }
}

void UnkClass_805764CC::createGimmicks(){if (mGimmickGlobal){mGimmickGlobal->spawnAll();}}

void UnkClass_805764CC::updateGimmickGlobal(){if (mGimmickGlobal){mGimmickGlobal->updateGlobal();}}

// Look for mines near the player.
void UnkClass_805764CC::scanMapMines() {
    if (cf::CfGameManager::isMapReady() && mMapMineManager) {
        mMapMineManager->ScanPoints();
    }
}

// TEST_FUNC_205C
void UnkClass_805764CC::updateMapMines(){if (mMapMineManager){mMapMineManager->UpdateAll();}}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Next serial number for a new object; never zero.
static void advanceObjectSerial(UnkClass_805764CC* manager) {
    u32 serial = manager->mObjectSerial + 1;
    if ((serial & 0x80000000) || serial == 0) {
        serial = 1;
    }
    manager->mObjectSerial = serial;
}

// Hands the record's model parts to a player or human npc.
static inline void setSpawnParts(cf::CfObject* obj, const CfSpawnRecord* record) {
    obj->setResId(0, record->w00);
    obj->setResId(1, record->getW04());
    obj->setResId(2, record->w08);
    obj->setResId(4, record->w0C);
    obj->setResId(3, record->w10);
    obj->setResId(5, record->w14);
    obj->setResId(6, record->w18);
    if (record->h1E != 0) {
        obj->setResId(7, record->w18);
    }
}

cf::CfObject* UnkClass_805764CC::createObject(u32 mask, const CfSpawnRecord* record,
                                                   cf::CfObjectImpl* impl) {
    const char* name;
    cf::CfObject* obj = NULL;
    ResInfoTable* res = CfRes_getInstanceField();
    u16 kind = mask;
    u32 dataId = 0;
    u32 resourceId = 0;
    if (record != NULL) {
        resourceId = record->w00;
        dataId = record->getW04();
    }

    switch (kind) {
    case cf::CfObject::KIND_MAP:
        obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectMap();
        if (obj != NULL) {
            obj->mResToken = dataId;
            obj->mObjectId = mObjectSerial;
            advanceObjectSerial(this);
        }
        break;

    case cf::CfObject::KIND_PC: {
        ResInfoEntry* motionEntry;
        ResInfoEntry* weaponMotionEntry;
        ResInfoEntry* battleMotionEntry;
        ResInfoEntry* soundEntry;
        ResInfoEntry* effectEntry;
        bool needSlot;
        if (res != NULL) {
            if (record->h24 != 0) {
                obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectNpc(1);
            } else {
                obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectPc();
            }
        }
        u32 pcId = Tok_GetParam1(dataId);
        if (obj == NULL) break;

        // Party member 3 leaves and 8 joins at story step 0x2A; outside that they get no slot.
        int slot = -1;
        needSlot = true;
        if (pcId == 3 && cf::CfGameManager::getStoryProgress() >= 0x2a) {
            needSlot = false;
        } else if (pcId == 8 && cf::CfGameManager::getStoryProgress() < 0x2a) {
            needSlot = false;
        } else {
            slot = CfRes_acquireSlot(pcId, 1, 0);
            if (slot < 0) {
                cfResNopValueSink(0);
            }
        }

        int hash = -1;
        int handle = -1;
        int wasLoaded = 0;
        if (res != NULL && slot >= 0 && record->h24 == 0) {
            wasLoaded = CfRes_hasTblHandle(resourceId);
            handle = CfRes_registerTblHandle(resourceId);
            if (handle >= 0) {
                hash = CfRes_getInstanceField()->hashIndex11(slot);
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
            move->mWeaponMounts[0] = record->h1C;
            move->mWeaponMounts[1] = record->h1E;
            move->mWeaponIds[0] = record->h20;
            move->mWeaponIds[1] = record->h22;
            if (handle >= 0) {
                motionEntry = CfRes_getPcMotionEntry(slot);
                weaponMotionEntry = CfRes_getPcWeaponMotionEntry(slot);
                battleMotionEntry = CfRes_getPcBattleMotionEntry(slot);
                soundEntry = CfRes_getPcSoundEntry(slot);
                effectEntry = CfRes_getPcEffectEntry(slot);
                motionEntry->field_0x34 = handle;
                weaponMotionEntry->field_0x34 = handle;
                battleMotionEntry->field_0x34 = handle;
                soundEntry->field_0x34 = handle;
                effectEntry->field_0x34 = handle;
                mask = 0x2;
                if (!wasLoaded) {
                    CfRes_releaseCachedBase(effectEntry, true);
                    motionEntry->field_0x04 = 0;
                    weaponMotionEntry->field_0x04 = 0;
                    battleMotionEntry->field_0x04 = 0;
                    effectEntry->field_0x04 = 0;
                    soundEntry->field_0x04 = 0;
                    // Take the handle away from every other entry.
                    for (int i = 0; i < 7; i++) {
                        if (i == slot) continue;
                        ResInfoEntry* otherMotion = CfRes_getPcMotionEntry(i);
                        if (otherMotion->field_0x34 != handle) continue;
                        ResInfoEntry* otherWeaponMotion = CfRes_getPcWeaponMotionEntry(i);
                        ResInfoEntry* otherBattleMotion = CfRes_getPcBattleMotionEntry(i);
                        ResInfoEntry* otherSound = CfRes_getPcSoundEntry(i);
                        ResInfoEntry* otherEffect = CfRes_getPcEffectEntry(i);
                        CfRes_releaseCachedBase(otherEffect, true);
                        otherMotion->field_0x04 = 0;
                        otherWeaponMotion->field_0x04 = 0;
                        otherBattleMotion->field_0x04 = 0;
                        otherEffect->field_0x04 = 0;
                        otherSound->field_0x04 = 0;
                        otherMotion->field_0x34 = 0;
                        otherWeaponMotion->field_0x34 = 0;
                        otherBattleMotion->field_0x34 = 0;
                        otherSound->field_0x34 = 0;
                        otherEffect->field_0x34 = 0;
                    }
                }
            } else {
                mask = 0x80000008;
            }
            advanceObjectSerial(this);
        } else if (needSlot) {
            if (obj != NULL) {
                delete obj;
                obj = NULL;
            }
        } else {
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            move->setResEntrySerial(hash);
            move->setResEntryIndex(slot);
            move->setSharedSlot(handle);
            setSpawnParts(move, record);
            move->mObjectId = mObjectSerial;
            mask = 0x80000008;
            advanceObjectSerial(this);
        }
        break;
    }

    case cf::CfObject::KIND_ENE:
    case cf::CfObject::KIND_NPC:
        if (res != NULL) {
            if (kind == 0x4) {
                obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectEne();
            } else {
                obj = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectNpc(0);
            }
            cf::CfObjectMove* move = static_cast<cf::CfObjectMove*>(obj);
            if (move != NULL) {
                move->setResEntrySerial(0);
                move->setResEntryIndex(-1);
                move->setResId(0, resourceId);
                move->setResId(1, dataId);
                move->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
            }
        }
        break;

    case cf::CfObject::KIND_OBJ:
        if (res != NULL) {
            cf::CfObjectObj* object = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectObj();
            obj = object;
            if (object != NULL) {
                object->setup(dataId, resourceId);
                object->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
            }
        }
        break;

    case cf::CfObject::KIND_TBOX:
        if (res != NULL) {
            cf::CfObjectTbox* tbox = new ((unsigned long)CfRes_getHeapHandle()) cf::CfObjectTbox();
            obj = tbox;
            if (tbox != NULL) {
                tbox->setup(dataId, resourceId);
                tbox->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
            }
        }
        break;

    case cf::CfObject::KIND_EFFECT:
        if (res != NULL) {
            if (mEffectList.size() < mEffectList.capacity()) {
                obj = new ((unsigned long)CfRes_getAllocHandle()) cf::CfObjectEff();
            }
            cf::CfObjectEff* effect = static_cast<cf::CfObjectEff*>(obj);
            if (effect != NULL) {
                name = "";
                effect->mObjectNameLen = strlen(name);
                strcpy(effect->mObjectName, name);
                effect->mDataIndex = Tok_GetParam3(resourceId);
                effect->mResToken = dataId;
                effect->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
            }
        }
        break;

    case cf::CfObject::KIND_ATTR:
        if (res != NULL) {
            cf::CfObjectColl* coll = new (CfRes_getAllocHandle()) cf::CfObjectColl();
            obj = coll;
            if (coll != NULL) {
                coll->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
                coll->setVisible(1);
            }
        }
        break;

    case cf::CfObject::KIND_POINT:
        if (res != NULL) {
            cf::CfObjectPoint* point = new (CfRes_getAllocHandle()) cf::CfObjectPoint();
            obj = point;
            if (point != NULL) {
                point->mObjectId = mObjectSerial;
                advanceObjectSerial(this);
                point->setVisible(1);
            }
        }
        break;
    }

    if (gmGameFlags & 0x40000) {
        mask |= 0x10000;
    }
    if (obj != NULL) {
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
u32 UnkClass_805764CC::addToLists(cf::CfObject* obj) {
    u8 flag;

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

    // One exit for the whole chain, as in retail.
    flag = 0;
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
void UnkClass_805764CC::removeObject(cf::CfObject* obj) {
    if (obj == 0) {
        return;
    }
    if (cf::CfGameManager::getCamera() != 0 &&
        cf::CfGameManager::getCamera()->getTarget() == obj) {
        cf::CfGameManager::getCamera()->setTarget(0);
    }
    CfCamEventManager* camMgr = CfCamEventManager::getInstance();
    if (camMgr != 0) {
        for (int i = 0; i < 3; i++) {
            cf::CfCam* slot = camMgr->getSlot(i);
            if (slot != 0 && slot->getTarget() == obj) {
                slot->setTarget(0);
            }
        }
    }
    if (obj->isPcKind()) {
        s16 id = static_cast<cf::CfObjectMove*>(obj)->getSharedSlot();
        CfRes_decResRefByHandle(obj->getDataIndex());
        if (id >= 0) {
            CfRes_decTblRefByIdx(id);
        }
    } else if (obj->testKindBit31()) {
        CfRes_decResRefByHandle(obj->getDataIndex());
    } else if (obj->isEneKind()) {
        cf::CfObjectEne* container = static_cast<cf::CfObjectEne*>(static_cast<cf::CfObjectMove*>(obj));
        bool busy = container->isDead() != 0 || container->testLoadBit27() != 0;
        if (!busy) {
            CPartsChange_TeardownContainer(container, 1);
        } else {
            if (container->getSoundRecord() >= 0) {
                CfSoundMan_StopSoundSlots(container->getSoundRecord(), container->getObjectId(), 0xa);
            }
            cf::CfPartyInfo* voice = findPartyInfoOf(container);
            if (voice != 0 && voice->FindVoiceIndex(container->getObjectId()) >= 0) {
                CPartsChange_ResetBattleEntry(container, 0, 0);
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
    if (obj != 0) {
        delete obj;
    }
}

// Take an object out of the list of its kind.
void UnkClass_805764CC::removeFromLists(cf::CfObject* obj) {
    if (obj == 0) {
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
void UnkClass_805764CC::removeByKind(u32 mask) {
    for (reslist<cf::CfObject*>::iterator it = mObjList.begin(); it != mObjList.end();) {
        cf::CfObject* data = *it;
        ++it;
        if (mask & data->mKindFlags) {
            removeObject(data);
        }
    }
}

// Remove the attribute areas with this parameter.
void UnkClass_805764CC::removeAttrAreas(u32 value) {
    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;
        if (data->mAreaType == cf::CfObjectColl::AREA_ATTR && (s32)value == (s32)(u16)data->mAreaParam) {
            removeObject(data);
        }
    }
}

// Remove the event areas with this name, or all of them for a null name.
void UnkClass_805764CC::removeEventAreas(const char* name) {
    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end();) {
        cf::CfObjectColl* data = static_cast<cf::CfObjectColl*>(*it);
        ++it;

        if (data->mAreaType == cf::CfObjectColl::AREA_EVENT) {
            if (name == NULL || strcmp(data->mNames[0].c_str(), name) == 0) {
                removeObject(data);
            }
        }
    }
}

// Collect the map jumps and warp points in mFoundAreas.
void UnkClass_805764CC::collectJumpAreas() {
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
void UnkClass_805764CC::collectAttrAreas(int id) {
    mFoundAreas.clear();

    for (reslist<cf::CfObject*>::iterator it = mAreaList.begin(); it != mAreaList.end(); ++it) {
        cf::CfObject* data = *it;
        cf::CfObjectColl* payload = static_cast<cf::CfObjectColl*>(data);
        s32 type = payload->mAreaType;
        if (type == cf::CfObjectColl::AREA_ATTR && id == (u16)payload->mAreaParam) {
            addToList(&mFoundAreas, data);
        }
    }
}

void resetObjectSerial(UnkClass_805764CC* mgr) {
    mgr->mObjectSerial = 0x10000;
}

// Inlined by areObjectsReady once per list.
static bool listReady45A0(reslist<cf::CfObject*>* list) {
    _reslist_node<cf::CfObject*>* cur = list->mStartNodePtr->mNext;
    while (cur != list->mStartNodePtr) {
        cf::CfObject* data = cur->mItem;
        if (data->testKindBit16() && !data->isReady()) {
            return false;
        }
        cur = cur->mNext;
    }
    return true;
}

// Whether every shown object of the four lists has finished loading.
bool areObjectsReady() {
    UnkClass_805764CC::getInstance();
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

// name-guess: isLineBlocked (inlined in retail)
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
    if (scene->unkB4 != 0) {
        hit = isLineBlocked(scene->unkB4, posB + ml::CVec3(0.0f, 1.0f, 0.0f),
                            posA + ml::CVec3(0.0f, 1.0f, 0.0f), modeNear);
    }
    if (outHit != 0) {
        *outHit = hit;
    }
    float rate = modeNear != 0 ? 0.5f : 0.4f;
    return *outDist < scale * (hit != 0 ? rate : 1.0f);
}

// Whether the object is an actor of the named kinds 4 to 8.
s32 isNamedEneObject(cf::CfObjectMove* obj) {
    s32 result = 0;
    if (obj != 0) {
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
    if (gEventSequenceFlags.test(0x40)) {
        return 0;
    }
    s32 accepted;
    s32 result = 0;
    accepted = 0;
    if (obj != 0) {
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

s32 hudCtrlSlot46(cf::CfObjectEne* obj) {
    // Kills an enemy that is not in the current battle: sets its HP to 0 and returns 1.
    s32 flag;
    cf::CBattleManager* mgr = cf::CBattleManager::getInstance();
    flag = 0;
    if (obj->isDead() != 0 || (obj->mLoadFlags & 0x08000000) != 0) {
        flag = 1;
    }
    if (flag == 0) {
        if ((obj->mKindFlags & 0x08000000) == 0) {
            if (mgr != 0) {
                if (mgr->listHasValue(obj) != 0) {
                    cf::CActParamAnimGame* anim = obj->mTarget[0];
                    s32 bit = 0;
                    if (anim != 0) {
                        bit = (anim->field4EC >> 18) & 1;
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
void UnkClass_805764CC::loadNearestObjects(ShownObjectList* buf) {
    std::sort(buf->begin(), buf->end(), cmpSortValue);
    testResInfoFlag(0x10);
    testResInfoFlag(0x40);
    if (getGimmickGlobal() != 0) {
        getGimmickGlobal()->testFlag15();
    }
    testResInfoFlag(0x20);
    bool hasVal = mPurgeTimer != 0;
    bool lateFlag = gflagGateMask8() != 0 && getGlobalU16_4314() >= 4;
    u32 v;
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
            v = obj->getResToken();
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
void UnkClass_805764CC::collectShownObjects(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   ShownObjectList* listSrc, float speed) {
    if (list->empty()) {
        return;
    }

    ml::CVec3 basePos;
    if (anchor != 0) {
        basePos = *anchor->getPosVector();
    }

    float baseRange = speed + sEneReleaseR;
    float curRange = baseRange;
    cf::CfGameManager::isInBattle();

    int gFlag20 = gflagHasMask(0x20);
    int camFlag = cf::CfGameManager::isGlobalCamFlagSet(0x02000000) != 0;
    gflagNandMask(0x20);
    int resFlag10 = testResInfoFlag(0x10) != 0;
    int resFlag40 = testResInfoFlag(0x40) != 0;
    int camBit15 = getGimmickGlobal() != 0 ? getGimmickGlobal()->testFlag15() : 0;
    int scaleBase = isShortRange();
    int resFlag20 = testResInfoFlag(0x20) != 0;
    int resE24 = cf::CfGameManager::getE24Bit22();

    // After more than four frames under these flags, start the ten frame
    // countdown that drops cached resources.
    if ((resFlag10 && resFlag40) || (resFlag20 && gflagGateMask8() != 0)) {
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
            if (cf::CfGameManager::getE24Bit22() != 0 && testResInfoFlag(0x30) != 0) {
                sub = true;
            }
            CfRes_callFunc_68110(sub);
        } else {
            CfRes_callFunc_68078();
        }
    }

    if (resFlag10 && resFlag40) {
        curRange = 10.0f;
    } else if (scaleBase != 0) {
        curRange = 30.0f;
    } else if (camBit15 != 0) {
        curRange *= 0.5f;
    } else if (resFlag10) {
        curRange *= 0.5f;
    } else if (resFlag20 && resFlag40) {
        curRange = 30.0f;
    } else if (resFlag20) {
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
            if (!resFlag10) {
                fadeRange = range;
                if ((type & 0x04) != 0 && !resFlag10) {
                    fadeRange *= 3.0f;
                    boosted = true;
                    range = fadeRange;
                }
            }
            if ((type & 0x10) != 0) {
                bit10Flag = true;
            }
            if ((type & 0x40) != 0) {
                bit40Flag = true;
            }
        }
        if (obj->testObjectFlags(8) != 0 || obj->testKindBit16() != 0) {
            obj->requestLoad();
            continue;
        }
        if (camFlag) {
            if (obj->getLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                obj->requestUnload();
            }
            continue;
        }
        if (anchor == 0) {
            continue;
        }

        float dist;
        bool special = bit10Flag || bit40Flag;
        float testRange = special ? baseRange : curRange;
        u32 inRange = isInDispRange(0, testRange, basePos, *obj->getPosVector(),
                                           obj->isEneKind(), boosted, &dist, 0);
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
                cf::CfObjectActor* owner = MapFx_ResolveOwner(obj);
                if (owner != 0 && isNamedEne(static_cast<cf::CfObjectEne*>(owner)) != 0) {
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
                cf::CfGameManager::isGlobalCamFlagSet(0x09800000) == 0) {
                float remaining = fadeRange - dist;
                if (gFlag20 != 0 && obj->isEneKind() != 0 && obj->isReady() != 0) {
                    obj->fadeIn(20.0f);
                } else if (bit10Flag || bit40Flag) {
                    if (obj->isEneKind() != 0 && obj->getTransparency() > 0.0f) {
                        obj->fadeIn(20.0f);
                    }
                    if (obj->getSubModel() != 0) {
                        obj->getSubModel()->vfunc88(0);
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
            if (enemy->isDead() != 0 || enemy->testLoadBit27() != 0) {
                busy = 1;
            }
            if (busy != 0) {
                continue;
            }
            if (resFlag10 && resFlag40 && isNamedEne(enemy) != 0) {
                if (obj->testLoadFlags(cf::CfObject::LOAD_UNLOAD) == 0) {
                    if (obj->testLoadFlags(0x04000000) != 0) {
                        obj->requestLoad();
                    } else {
                        obj->requestUnload();
                        obj->addLoadFlags(0x04000000);
                    }
                }
                continue;
            }
            busy = hudCtrlSlot46(enemy);
            if (busy != 0) {
                continue;
            }
            if (enemy->getPopSerial() != 0) {
                if (enemy->testKindBit26() != 0) {
                    removeObject(enemy);
                } else if (findPartyLeaderOf(enemy) == 0) {
                    removeObject(enemy);
                }
            } else if (busy == 0) {
                if (resE24 != 0) {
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
void UnkClass_805764CC::removeByPopTime(reslist<cf::CfObject*>* list) {
    int big = testResInfoFlag(0x04000000) != 0;
    int small = testResInfoFlag(0x100) != 0;
    if (cf::CfGameManager::isSceneLoading() == 0 || big != 0) {
        if (small == 0) {
        s32 ctx = CfT_GetTimeOfDay();
        cf::CBattleManager::getInstance();
        reslist<cf::CfObject*>::iterator it = list->begin();
        while (it != list->end()) {
            cf::CfObjectEne* p = static_cast<cf::CfObjectEne*>(*it);
            it++;
            if (p->isRemoveRequested() == 0) {
                u8 matched = p->getEneBdatColumn("POP_TIME").b;
                if (matched != 0 && CPartsChange_CheckReloadGate(ctx, matched) == 0 &&
                    p->hasActorStatus(0x802) != 0) {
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
void UnkClass_805764CC::updateDispRange(cf::CfObjectMove* arg) {
    if (arg == 0) return;
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    if (gflagHasMask(2) == 0) {
    removeByPopTime(&mEneList);
    }
    if (gmShortRangeTimer > 0.0f) {
        float dt = CfT_PlayRateGet();
        gmShortRangeTimer -= dt;
        float updated = gmShortRangeTimer;
        if (updated < 0.0f) {
            gmShortRangeTimer = 0.0f;
        }
    }
    int result = 0;
    cf::CBattleManager* battle;
    if (cf::CfGameManager::getE24Bit22() == 0 && (battle = cf::CBattleManager::getInstance()) != 0) {
        result = battle->getChain()->isBattleType();
    }
    if (result == 0) {
        ShownObjectList buf;
        collectShownObjects(arg, &mEneList,
                      &buf, sCurEneDispR);
        collectShownObjects(arg, &mNpcList,
                      &buf, sNpcReleaseR);
        loadNearestObjects(&buf);
    }
}

// Hide the objects of one kind around a target (script command setDispOffArea).
void UnkClass_805764CC::setDispOffArea(cf::CfObject* target, int flag, float value) {
    if (flag) {
        mDispOffId = target->getObjectId();
        mDispOffDistance = value;
    } else {
        mDispOffId = 0;
        mDispOffDistance = 0.0f;
        hideInArea(0, &mEneList, flag, 0.0f);
        hideInArea(0, &mNpcList, flag, 0.0f);
    }
    gflagSetOrClear(4, flag);
}

// Fade the objects of a list out while the target is near them, and in again afterwards. The distance buffer is a
// plain Vec: an ml::CVec3 would add a constructor call that retail lacks.
void UnkClass_805764CC::hideInArea(cf::CfObject* partner,
                              reslist<cf::CfObject*>* list, int flag, float limit) {
    reslist<cf::CfObject*>::iterator it = list->begin();
    while (it != list->end()) {
        cf::CfObject* obj = *it;
        it++;
        if (obj->testKindBit16() == 0 && cf::CfGameManager::isGlobalCamFlagSet(0x1000000) == 0) {
            bool apply = true;
            if (flag == 0) {
                // Level gate: only boost objects above the zero level.
                if (obj->testObjectFlags(cf::CfObject::OBJ_VISIBLE) != 0 && obj->getAppearAlpha() > 0.0f) {
                    static_cast<cf::CfObjectMove*>(obj)->fadeIn(20.0f);
                } else {
                    apply = false;
                }
            } else if (partner != 0) {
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
void updateDispOffArea(UnkClass_805764CC* mgr) {
    if (gflagHasMask(4) == 0) return;
    if (cf::CfGameManager::isSceneLoading() != 0) return;
    cf::CfGameManager::setPartyPointsEnabled(0);
    cf::CfObject* partner = findObjectById(mgr->mDispOffId);
    float limit = mgr->mDispOffDistance;
    if (partner != 0) {
        mgr->hideInArea(partner, &mgr->mEneList, 1, limit);
        mgr->hideInArea(partner, &mgr->mNpcList, 1, limit);
    }
}

UnkClass_805764CC* getGameMgr() { return getInstance(); }

reslist<cf::CfObject*>* getPcObjList() { return &getInstance()->mPcList; }

// Singleton reslist addressors and first-item helpers.
reslist<cf::CfObject*>* getEneObjList() { return &getInstance()->mEneList; }

reslist<cf::CfObject*>* getNpcObjList() { return &getInstance()->mNpcList; }

reslist<cf::CfObject*>* getObjKindList() { return &getInstance()->mObjKindList; }

reslist<cf::CfObject*>* getEffectObjList() { return &getInstance()->mEffectList; }

reslist<cf::CfObject*>* getAreaObjList() { return &getInstance()->mAreaList; }

reslist<cf::CfObject*>* getTboxObjList() { return &getInstance()->mTboxList; }

reslist<cf::TboxInfo>* getTboxInfoList();

// Remove every treasure box and forget the saved ones (script command clearTbox).
reslist<cf::TboxInfo>* getTboxInfoList();
reslist<cf::TboxInfo>* getTboxInfoList() { return &getInstance()->mTboxInfoList; }

reslist<cf::CfObject*>* findJumpAreas() {
    UnkClass_805764CC* obj = getInstance();
    obj->collectJumpAreas();
    return &obj->mFoundAreas;
}

reslist<cf::CfObject*>* findAttrAreas(int id) {
    UnkClass_805764CC* obj = getInstance();
    obj->collectAttrAreas(id);
    return &obj->mFoundAreas;
}

// First object of the list that is not about to be removed.
cf::CfObject* firstLiveObject(reslist<cf::CfObject*>* list) {
    if (list->empty()) {
        return 0;
    }
    cf::CfObject* item = *list->begin();
    if (item->isRemoveRequested() != 0) {
        return nextLiveObject(list, item);
    }
    return *list->begin();
}

// Next object after obj that is not about to be removed.
cf::CfObject* nextLiveObject(reslist<cf::CfObject*>* list, cf::CfObject* obj) {
    if (obj == 0) {
        return 0;
    }
    reslist<cf::CfObject*>::iterator it = std::find(list->begin(), list->end(), obj);
    cf::CfObject* next = 0;
    if (it != list->end() && ++it != list->end()) {
        next = *it;
    }
    if (next != 0 && next->isRemoveRequested()) {
        return nextLiveObject(list, next);
    }
    return next;
}

// Find an object by its id in the sorted ring.
cf::CfObject* UnkClass_805764CC::findObject(int id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC* inst = ::getInstance();
    ObjectRing* ctx = &inst->mObjectsById;
    int lo = 0;
    unsigned long count = ctx->size();
    ctx->capacity();
    if (count == 0) {
        return 0;
    }
    cf::CfObject* entry = (*ctx)[0];
    if (entry->getObjectId() == (u32)id) {
        return entry;
    }
    if ((u32)id < entry->getObjectId()) {
        return 0;
    }
    entry = (*ctx)[(int)count - 1];
    if (entry->getObjectId() == (u32)id) {
        return entry;
    }
    if ((u32)id > entry->getObjectId()) {
        return 0;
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
        // Retail tests the same difference again.
        if (delta >= 0) {
            lo = mid + 1;
        }
    }
    return 0;
}

cf::CfObject* gmFirstObject() { return firstLiveObject(&getInstance()->mObjList); }

// Next object of the list of all objects.
cf::CfObject* gmNextObject(cf::CfObject* obj) {
    return nextLiveObject(&getInstance()->mObjList, obj);
}

// Find an object by its id.
cf::CfObject* findObjectById(int id) {
    UnkClass_805764CC* obj = getInstance();
    cf::CfObject* result = obj->findObject(id);
    bool valid = false;
    if (result != 0 && result->isRemoveRequested() == 0) {
        valid = true;
    }
    return valid ? result : 0;
}

// Raises CfObjectPc::setupFrame on every listed player object whose data index matches itemId.
void setupPcFrame(u32 itemId, u32 frame) {
    getGlobalU32_40F4();
    reslist<cf::CfObject*>* list = getPcObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
        cf::CfObjectPc* pc = static_cast<cf::CfObjectPc*>(*it);
        if (itemId == pc->getDataIndex()) {
            pc->setupFrame(frame);
        }
    }
}

void addTboxInfo(cf::CfObjectTbox* obj) {
    if (obj != 0) {
        pushTboxInfo(getTboxInfoList(), obj->getTboxInfo());
    }
}

// Store the data of a treasure box so that it comes back when the player returns to the area.
void pushTboxInfo(reslist<cf::TboxInfo>* list, cf::TboxInfo* src) {
    s32 index = 0;
    u32 off = 0;
    s32 count;
    _reslist_node<cf::TboxInfo>* sentinel = list->mStartNodePtr; // r9: loaded before the loop
    count = list->mCapacity;                 // r8: loaded once
    while (index < count) {
        // Free entries have a null link. Retail reads the pool pointer again in every step.
        if (*(_reslist_node<cf::TboxInfo>**)((u8*)list->mList + off) == 0) {
            break;
        }
        off += 0x24;
        index++;
    }
    // Read again after the search, as in retail.
    _reslist_node<cf::TboxInfo>* slot = &list->mList[index];
    cf::TboxInfo* dst = &slot->mItem;
    if (dst != 0) {
        // The copy stands in the try block of reslist::setItem.
        try {
            dst->mObjectId = src->mObjectId;
            dst->mPos.x = src->mPos.x;
            dst->mPos.y = src->mPos.y;
            dst->mPos.z = src->mPos.z;
            dst->mRotY = src->mRotY;
            dst->mTag = src->mTag;
            dst->mRow = src->mRow;
            dst->mMapId = src->mMapId;
            dst->mAreaId = src->mAreaId;
        } catch (...) {
            throw;
        }
    }
    slot->mNext = sentinel;
    // Read again, as in retail.
    slot->mPrev = sentinel->mPrev;
    sentinel->mPrev->mNext = slot;
    sentinel->mPrev = slot;
}

// Empty the list of stored treasure boxes and allocate it again.
void clearTboxInfoList() {
    reslist<cf::TboxInfo>* obj = getTboxInfoList();
    obj->destroy();
    obj->reserve(CfRes_getAllocHandle(), 0x14);
}

// Forget the stored data of a treasure box.
void removeTboxInfo(cf::CfObject* obj) {
    if (obj == 0) {
        return;
    }
    UnkClass_805764CC* singleton = getInstance();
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
    UnkClass_805764CC* ctx = getInstance();
    u16 langA = getGlobalU16_3E42();
    u16 langB = getGlobalU16_3E44();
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
        // No null test, as in retail.
        obj->setPos(&(*it).mPos);
        obj->setRotY((*it).mRotY);
        obj->setObjScale(1.5f);
        obj->maskField_6C(0x20000000, 1);
        obj->fadeIn(20.0f);
        (*it).mObjectId = obj->getObjectId();
    }
}

// With 20 or more stored treasure boxes, remove the oldest one.
void removeOldestTbox() {
    UnkClass_805764CC* ctx = getInstance();
    if (ctx->mTboxInfoList.size() < 0x14) {
        return;
    }
    reslist<cf::TboxInfo>::iterator it = ctx->mTboxInfoList.begin();
    if ((*it).mObjectId != 0) {
        cf::CfObject* hit = findObjectById((*it).mObjectId);
        if (hit != 0) {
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
    UnkClass_805764CC* ctx = getInstance();
    cf::CfObject* next = nextLiveObject(&ctx->mPcList, obj);
    return next;
}

cf::CfObject* nextEneObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    cf::CfObject* next = nextLiveObject(&ctx->mEneList, obj);
    return next;
}

cf::CfObject* nextNpcObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return nextLiveObject(&ctx->mNpcList, obj);
}

cf::CfObject* nextObjKindObject(cf::CfObject* obj) {
    UnkClass_805764CC* mgr = getInstance();
    return nextLiveObject(&mgr->mObjKindList, obj);
}

cf::CfObject* nextEffectObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return nextLiveObject(&ctx->mEffectList, obj);
}

cf::CfObject* nextAreaObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return nextLiveObject(&ctx->mAreaList, obj);
}

cf::CfObject* nextMapObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return nextLiveObject(&ctx->mMapList, obj);
}

cf::CfObject* nextTboxObject(cf::CfObject* obj) {
    UnkClass_805764CC* ctx = getInstance();
    return nextLiveObject(&ctx->mTboxList, obj);
}

// us-800b82c0: while the effect system is up, every effect in the BE8 pool
// (only kind 0x20, cf::CfObjectEff, is filed there) drops its binding to the
// released resource (IResInfo passes the entry's +0x10 handle).
void detachEffectResource(void* bound) {
    if (cf::CfGameManager::getResetDataPtr() == 0) {
        return;
    }
    cf::CfObjectEff* eff = static_cast<cf::CfObjectEff*>(firstEffectObject());
    while (eff != 0) {
        eff->detachResource(static_cast<u8*>(bound));
        eff = static_cast<cf::CfObjectEff*>(nextEffectObject(eff));
    }
}

// Release the resource of every enemy and NPC with this resource number.
void releaseResBySerial(s32 arg) {
    if (arg < 0) {
        return;
    }
    for (s32 i = 0; i < 2; i++) {
        reslist<cf::CfObject*>* list = i != 0 ? getNpcObjList() : getEneObjList();
        for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); it++) {
            cf::CfObjectMove* object = static_cast<cf::CfObjectMove*>(*it);
            if (arg == object->getResEntrySerial()) {
                object->releaseRes();
            }
        }
    }
}

#pragma dont_inline reset  // noinline-ok: closes the block above

// Whether any treasure box is inside the area.
// name-guess: inlined in retail
static bool isTboxInArea(cf::CfObjectColl* coll) {
    reslist<cf::CfObject*>* list = getTboxObjList();
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        if (coll->hitTest(*it, 0, 0.0f)) {
            return true;
        }
    }
    return false;
}

// Squared horizontal length.
// name-guess: inlined in retail
static float lenXZSq(const ml::CVec3& v) {
    return v.x * v.x + v.z * v.z;
}

// ------------------------------------------------------------------
// Per-frame scan over the object reslist (getAreaObjList): find the closest
// object matching the caller's acquisition request and drive the global
// event flags / sequence counters accordingly.
s32 UnkClass_805764CC::updateAreas(cf::CfObjectMove* arg) {
    cf::CfGameManager* gm = cf::CfGameManager::getInstance();
    bool b64 = false;
    bool b63 = false;
    bool flagR20 = false;
    bool flagR19 = false;
    bool b62 = false;
    bool b61 = false;

    bool gate69 = gmTestGameFlags(0x02000400);
    bool gate13 = gmTestGameFlags(0x00040000);
    bool eligible = (gmGameFlags & 0x00400000) != 0 || gate13 || gate69;
    bool b65 = cf::CfGameManager::checkUnkFlag(6);
    bool gateBits = (gmGameFlags & 0x00080004) != 0;

    u32 sp68 = gm->isSceneActive();
    u32 sp6C = gm->isSceneReadyForInput();

    if (arg == 0 || !arg->isReady()) {
        return 0;
    }
    if ((gmGameFlags & 0x80) == 0) {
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
    bool b60 = false;

    // A running chain attack suppresses acquisition candidates.
    if (cf::CBattleManager::getInstance() != 0) {
        b60 = cf::CBattleManager::getInstance()->isChainActive();
    }

    cf::CfObjectActor* rec = MapFx_ResolveOwner(arg);
    s32 statusObj = rec != 0 ? rec->hasActorStatus(0x803) : 0;

    u32 inEventRange = cf::CfGameManager::isLeaderFree(0);
    float minDistSq = 1e+07f;
    bool found = false;
    cf::CfObjectColl* bestObj = 0;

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
                    if (item->hitTest(arg, 0, 0.0f)) {
                        minDistSq = 0.0f;
                        bestObj = item;
                        found = true;
                        flagR19 = true;
                    } else if (statusObj == 0 && item->hitTest(arg, 0, 75.0f)) {
                        float d = lenXZSq(*arg->getPosVector() - *item->getPosVector());
                        if (d < minDistSq) {
                            minDistSq = d;
                            bestObj = item;
                        }
                        if (statusObj == 0 && item->hitTest(arg, 0, 10.0f)) {
                            if (!eligible && sp6C != 0) {
                                flagR19 = true;
                            }
                        }
                    }
                }
            }
            if (b60) {
                keep = false;
            }
            // Retail makes this test even for a rejected candidate.
            int ab = item->hitTest(arg, 0, 0.0f);
            if (keep && ab != 0) {
                b64 = true;
                u32 f9c = item->mAreaParam;
                if (item->mAreaType == cf::CfObjectColl::AREA_TOWN) {
                    if (!eligible) {
                        cf::CfGameManager::startAreaScript(
                            item->mNames[0].c_str(), item->mNames[1].c_str(), item->mObjectId);
                    }
                    b62 = true;
                }
                s32 ty = item->mAreaType;
                if (ty == cf::CfObjectColl::AREA_LANDMARK && !eligible && sp68 == 0 && inEventRange != 0 && !found) {
                    if (!item->isFlagSet(0x80000)) {
                        item->mObjectFlags |= 0x80000;
                        if ((item->mAreaFlags & (cf::CfObjectColl::AREA_FOUND_LANDMARK | cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                            setGameFlag(FLAG_LAST_LANDMARK, item->mAreaParam >> 16);
                        }
                        if (item->isLandmarkFound() != 0) {
                            CUIWindowManager::createLandTelop(item->mAreaParam >> 16, 1);
                        } else {
                            item->setLandmarkFound(1);
                            if ((item->mAreaFlags & (cf::CfObjectColl::AREA_FOUND_LANDMARK | cf::CfObjectColl::AREA_FOUND_LOCATION)) != 0) {
                                // Sequence-counter ladders (ids 0x61/0x66).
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
                    b61 = true;
                    cf::CfGameManager::setLastLandmarkId(item->mAreaParam >> 16);
                } else if (f9c != 0) {
                    u32 lo = Tok_GetParam1(f9c);
                    u32 hi = Tok_GetParam2(f9c);
                    u32 id = Tok_GetParam3(f9c);
                    if (ty == cf::CfObjectColl::AREA_EVENT) {
                        cf::CfGameManager::preloadEvent(lo, hi, id);
                        flagR20 = true;
                    } else if (ty == cf::CfObjectColl::AREA_MAP_PRELOAD && !gate69 && !gate13) {
                        if (!gmGameFlags.test(0x400) && !flagR20 && !flagR19 &&
                            !gmGameFlags.test(0x20)) {
                            CfRes_runUpdatePipeline();
                            cf::CfGameManager::preloadMap(lo, hi, 0);
                            b63 = true;
                        }
                    } else if (ty == cf::CfObjectColl::AREA_MAP_JUMP && !gate69 && !gate13) {
                        ml::CVec3 out30 = item->getLerpPos();
                        cf::CfGameManager::jumpMapFromField(lo, hi, &out30, item->mNames[0].c_str(),
                                                            item->mJumpYaw);
                    } else if (ty == cf::CfObjectColl::AREA_WARP && !gate69 && !gate13) {
                        if (!isTboxInArea(item) && (gmGameFlags & 0x00200000) == 0) {
                            ml::CVec3 out24 = item->getLerpPos();
                            float fv = item->mJumpYaw;
                            cf::CfGameManager::jumpMapWithEffect(
                                lo, hi, &out24, item->mNames[0].c_str(), item->mEffectOut,
                                item->mSoundOut, item->mEffectIn, item->mSoundIn, fv);
                        }
                    }
                } else {
                    if ((item->mObjectFlags & 0x10000) != 0) {
                        count++;
                        accum += pos;
                    }
                }
            } else {
                if (item->mAreaType == cf::CfObjectColl::AREA_LANDMARK && ab == 0) {
                    item->mObjectFlags &= ~0x80000;
                }
            }
        }
        ++node;
    }

    if (count > 0) {
        // Move the acquirer to the centroid of the flagged objects.
        accum /= (float)count;
        arg->warp(&accum);
    }

    bool fired = false;
    if (!b63 && !eligible && sp6C != 0 && bestObj != 0) {
        gm->preloadPartyModels();
        fired = true;
    }
    if (!fired) {
        gmPauseFlags &= ~0x400;
    }
    if (!b61 && !eligible && sp68 == 0) {
        cf::CfGameManager::setLastLandmarkId(0);
    }
    if (!b63) {
        gmGameFlags &= ~0x10;
    }
    if (!flagR20) {
        gmGameFlags &= ~0x20;
    }
    if (!b62) {
        gm->stopAreaScript();
        if (b65) {
            gmGameFlags |= 8;
        }
    }
    return b64;
}

// us-800b8cc8 - refreshPartyStatus
// Per-party-member status refresh: for each occupied slot with a valid id,
// copy the source word into the status controller and either reset it (when
// the progress value reached the threshold or the lookup failed) or fire the
// trigger sub-object; finally mark the controller reloaded.
void refreshPartyStatus() {
    if (cf::CfGameManager::isSceneLoading() != 0 || cf::CfGameManager::isInBattle() != 0) {
        return;
    }
    cf::CtrlObjectParamPartyIds* ids = &CtrlObjectParam_GetSlotTableBase()->ids;
    float threshold = 0.0f;
    for (int i = 0; i < 6; i++) {
        s32 slotVal = ids->arr2[i];
        if (0 >= slotVal) continue;
        if (13 < slotVal) continue;
        cf::CtrlObjectParamEntry* chr = CtrlObjectParam_GetCharEntry((u16)slotVal);
        u32 src = *chr->mParam.mObjectState->getStateData();
        if (testActorStatus(&chr->mParam, &src, 0x1c) != 0 || chr->mParam.getHp() <= threshold) {
            chr->mParam.revive(1);
            chr->mParam.clearRecasts();
            chr->mParam.clearTimedStatuses();
        } else if (chr->mParam.isStatusActive(0x35) == 0) {
            chr->mParam.enterStatusId(0x35);
        }
        chr->mParam.updateTick(1, CfRes_getScene()->getFrameDelta());
    }
}

// Update every object of the frame, then remove those that asked for it. The first test is inverted to keep
// retail's block order.
void UnkClass_805764CC::updateObjects(cf::CfObjectMove* arg, int other) {
    updateDispRange(arg);
    updateDispOffArea(this);
    CfRes_getScene()->findCamera(-1);
    s32 gmActive = cf::CfGameManager::isMapReady();
    maybeNullThenFlag(0);
    reslist<cf::CfObject*>::iterator it;
    ResInfoTable* instField;
    instField = CfRes_getInstanceField();
    if (instField != 0) {
        instField->initHighGrid();
    }

    float one = 1.0f;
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
            u32 f68 = data->mObjectFlags;
            if ((f68 & cf::CfObject::OBJ_REMOVE) == 0) {
                if ((data->mKindFlags & cf::CfObject::KIND_ENE) == 0 || other == 0) {
                    data->update();
                    // When the next entry's key lookup fails, rewind the
                    // cursor so the (unchanged) node is visited again.
                    if (key != 0 && findObject((int)key) == 0) {
                        it = ++prev;
                    }
                }
            } else if ((f68 & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
                if ((data->mKindFlags & cf::CfObject::KIND_TBOX) != 0 && static_cast<cf::CfObjectMove*>(data)->mTarget[0] != 0) {
                    static_cast<cf::CfObjectMove*>(data)->mTarget[0]->tickAnimFrame();
                }
                data->updateFade();
            }
        }

        if ((data->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0) {
            cf::CfObjectMove* sub = getMoveObject(data);
            if (sub != 0 && sub->mModel != 0) {
                if ((sub->mObjectFlags & cf::CfObject::OBJ_FADE_OUT) == 0) {
                    if (sub->getTransparency() >= one) {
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
    if (probe != 0) {
        if (probe->isReady()) {
            updateAreas(arg);
        }
    }
    updateManagers();
    if (probe != 0) {
        static_cast<cf::CfObjectMap*>(probe)->refreshRegion();
    }
    if (instField != 0) {
        if (cf::CfGameManager::isSceneLoading() == 0 &&
            (gmPauseFlags & 0x4000000) == 0) {
            instField->tickIfFlagged();
        }
    }
    // Count nodes in the BEC list head (sentinel-terminated circular chain).
    sBecListNodeCount = mEffectList.size();
}

// Empty; retail calls them on the manager.
void UnkClass_805764CC::factoryEventNopA() {}

void UnkClass_805764CC::factoryEventNopB() {}

// Register a listener that is told about created and removed objects.
void UnkClass_805764CC::registerFactoryEvent(cf::IFactoryEvent* event) {
    if (event == 0) {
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

void UnkClass_805764CC::unlinkFactoryById(cf::IFactoryEvent* event) {
    mFactoryEvents.remove(event);
}

// Whether the pointer is a valid address and still belongs to a listed object.
int isLiveObject(cf::CfObject* obj) {
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();

    // Aligned, and inside MEM1 or MEM2.
    u32 a = (u32)obj;
    if ((a & 3) != 0 || 0x80000000 > a || 0x93800000 <= a) {
        return 0;
    }

    u32 val = obj->mObjectId;
    return inst->findObject(val) != 0;
}

// Group data of an enemy group, null without a group manager.
cf::CfPartyInfo* findPartyInfo(u32 id) {
    cf::CfPartyInfo* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->mPartsChangeMan;
    if (ca0 != NULL) {
        result = ca0->FindActorById(id);
    }

    return result;
}

// Group data of the group the enemy belongs to.
cf::CfPartyInfo* findPartyInfoOf(cf::CfObjectEne* obj) {
    u16 id = obj->mPopSerial;
    cf::CfPartyInfo* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->mPartsChangeMan;
    if (ca0 != NULL) {
        result = ca0->FindActorById(id);
    }

    return result;
}

// Leader of the group the enemy belongs to.
cf::CfObjectActor* findPartyLeaderOf(cf::CfObjectEne* obj) {
    cf::CfObjectActor* result = NULL;

    cf::CPartsChangeMan* ca0 = UnkClass_805764CC::getInstance()->mPartsChangeMan;
    if (ca0 != NULL) {
        result = ca0->FindActorByObj(obj);
    }

    return result;
}

// Find a party member or an enemy by its row number.
cf::CfObjectActor* findPcByDataId(s32 id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC::getInstance();
    cf::CfObject* obj = firstPcObject();
    while (obj != 0) {
        if (id == obj->mDataIndex) {
            return MapFx_ResolveOwner(obj);
        }
        UnkClass_805764CC::getInstance();
        obj = nextPcObject(obj);
    }
    return 0;
}

cf::CfObjectActor* findEneByDataId(s32 id) {
    if (id == 0) {
        return 0;
    }
    UnkClass_805764CC::getInstance();
    cf::CfObject* obj = firstEneObject();
    while (obj != 0) {
        if (id == obj->mDataIndex) {
            return MapFx_ResolveOwner(obj);
        }
        UnkClass_805764CC::getInstance();
        obj = nextEneObject(obj);
    }
    return 0;
}

// Whether every enemy that should be there is loaded. Only the third such call returns true.
int isPopReady() {
    if ((gmGameFlags & 0x400000) != 0) {
        CfRes_callFunc_68254();
    }
    if ((gmPauseFlags & 0x10) != 0 && gflagGateMask8() != 0) {
        return 0;
    }
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();
    if (inst->mPartsChangeMan != 0) {
        inst->mPartsChangeMan->UpdatePartyState(sCurEneDispR);
    }
    reslist<cf::CfObject*>* list = getEneObjList();
    float threshold = 0.0f;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getEffOwner__(*it);
        if (obj == 0) {
            continue;
        }
        if (((obj->mObjectFlags & cf::CfObject::OBJ_REMOVE) != 0) || ((obj->mObjectFlags & cf::CfObject::OBJ_FADE_REMOVE) != 0)) {
            continue;
        }
        if (obj->isReady() != 0) {
            continue;
        }
        // Type-id gate: stages preset their stage flag to 1 and clear it when
        // every earlier stage failed and the id doesn't match this stage.
        if (!obj->isNamed4to8()) {
            // Not in battle: movable, idle and without a target.
            if ((obj->mLoadFlags & cf::CfObject::LOAD_UNLOAD) != 0 || (obj->mObjectFlags & cf::CfObject::OBJ_VISIBLE) == 0 || (obj->mLoadFlags & cf::CfObject::LOAD_REQUEST) == 0 || obj->isVisible() != 0) {
                continue;
            }
            if (obj->mTarget[0] != 0) {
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
    UnkClass_805764CC* inst = UnkClass_805764CC::getInstance();
    // Loading may be skipped while gmPauseFlags has 0x40.
    if ((gmPauseFlags & 0x40) != 0 && mgr == 0 && inst->mPurgeTimer == 0) {
        return 1;
    }
    float dt = CfT_PlayRateGet();
    float accum = sPopWaitTime + dt;
    sPopWaitTime = accum;
    if (accum > 180.0f) {
        return 1;
    }
    if (inst->mPartsChangeMan != 0) {
        inst->mPartsChangeMan->UpdatePartyState(sCurEneDispR);
    }
    cf::CfObjectMove* player = cf::CfGameManager::getPlayer(0);
    reslist<cf::CfObject*>* list = getEneObjList();
    s32 processed = 0;
    for (reslist<cf::CfObject*>::iterator it = list->begin(); it != list->end(); ++it) {
        cf::CfObjectEne* obj = getEffOwner__(*it);
        if (obj != 0) {
            processed++;
            u32 flags68 = obj->mObjectFlags;
            // Objects about to be removed do not count.
            if ((flags68 & cf::CfObject::OBJ_REMOVE) == 0 && (flags68 & cf::CfObject::OBJ_FADE_REMOVE) == 0 &&
                obj->isReady() == 0) {
                // Named enemies only count near the player.
                if (obj->isNamed4to8()) {
                    // Proximity check against the player's position:
                    // horizontal (x/z) distance plus an absolute-Y gate.
                    if (player != 0) {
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
                           obj->isVisible() == 0 && obj->mTarget[0] == 0 &&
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
    UnkClass_805764CC* obj = getInstance();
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
    rec.setW04(token);
    return static_cast<cf::CfObjectMap*>(getInstance()->createObject(cf::CfObject::KIND_MAP, &rec, 0));
}

cf::CfObjectMap* gmCreateMap(u32 first, u32 second) {
    return gmCreateMapFromToken(Tok_Pack08(first, second));
}

cf::CfObject* gmCreateAttrArea() {
    return getInstance()->createObject(cf::CfObject::KIND_ATTR, 0, 0);
}

// Create a treasure box. The tag is its rank, the row selects its contents.
cf::CfObjectTbox* gmCreateTbox(u32 tag, u32 row, const ml::CVec3* pos, float angle) {
    u32 resA = CfRes_packFourFields(6, 0x53, 0, tag);
    u32 resB = CfRes_packFourFields(0xa, 0x53, 0, tag);
    CfSpawnRecord rec;
    rec.clear();
    rec.setW04(resA);
    rec.setW00(resB);
    UnkClass_805764CC* inst = getInstance();
    cf::CfObjectTbox* obj = static_cast<cf::CfObjectTbox*>(inst->createObject(cf::CfObject::KIND_TBOX, &rec, 0));
    if (obj != 0) {
        obj->setTboxTag(tag);
        // Kept in 32 bits until the call, as in retail.
        u16 w, v;
        w = getGlobalU16_3E44();
        v = getGlobalU16_3E42();
        obj->setTboxArea(v, w);
        obj->setTboxId(obj->getObjectId());
        obj->setTboxRow(row);
        obj->setTboxPos(pos);
        obj->setTboxRotY(angle);
        obj->setImpl(new (CfRes_getHeapHandle()) cf::CfObjectImplTbox);
    }
    return obj;
}

// Create the object a spawn record describes; the type in its resource token selects the class.
cf::CfObject* gmCreateObject(const CfSpawnRecord* record, cf::CfObjectImpl* impl) {
    u32 idx = CfRes_extractBits27_5(record->getW04());
    u32 mask = 0;
    switch (idx) {
    case 2:  mask = cf::CfObject::KIND_PC; break;
    case 3:  mask = cf::CfObject::KIND_NPC; break;
    case 4:  mask = cf::CfObject::KIND_ENE; break;
    case 6:  mask = cf::CfObject::KIND_OBJ; break;
    case 12: mask = 0x100000 | cf::CfObject::KIND_EFFECT; break;
    case 14: mask = 0x400000 | cf::CfObject::KIND_EFFECT; break;
    case 15:
    case 16:
    case 17: mask = 0x800000 | cf::CfObject::KIND_EFFECT; break;
    }
    return getInstance()->createObject(mask, record, impl);
}

// Same from two resource tokens.
cf::CfObject* gmCreateObjectFromTokens(u32 resA, u32 resB, cf::CfObjectImpl* impl) {
    CfSpawnRecord rec;
    rec.clear();
    rec.setW04(resA);
    rec.setW00(resB);
    return gmCreateObject(&rec, impl);
}

// Turn the red monochrome display of every model on or off.
void gmSetMono(u32 enable) {
    CfEnumListHolder holder;
    holder.get()->startEnumObjects(0x408, 0);
    for (u32 i = 0; i < holder.get()->getObjCount(); i++) {
        cf::CfObject* obj = findObjectById(holder.get()->getObjectIdAt(i));
        cf::CfObjectModel* model = dynamic_cast<cf::CfObjectModel*>(obj);
        if (model != 0) {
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

// Unlink and free every entry holding key.
// Same walk as reslist::remove, but retail has its own copy here with other registers.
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

