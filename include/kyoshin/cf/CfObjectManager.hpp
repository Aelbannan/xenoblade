#ifndef KYOSHIN_CFOBJECTMANAGER_HPP
#define KYOSHIN_CFOBJECTMANAGER_HPP
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CfPopManager.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include <functional>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/CGimmickGlobal.hpp"
#include "kyoshin/cf/CfCamSymbols.hpp"
namespace cf { class CfObjectPc; }
namespace cf { class CfObjectMove; }
namespace cf { class CfPopManager; }
namespace cf { class CfHikariItemManager; }
namespace cf { class CfObjectMap; }
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/TBoxInfo.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"

namespace cf {
class CfMapItemManager;
class CfMapMineManager;
class CfObjectActor;
}


#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/util/fixvector.hpp"

// name-guess: how many treasure boxes there can be.
enum { MAX_TBOX_INFO = 20 };

// name-guess: the manager's objects, sorted by object id.
typedef mtl::fixed_ring<cf::CfObject*, 0x2BE> ObjectRing;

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
    void removeAttrAreas(u32 value);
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

// Puts an entry in at its place. The place is found by the pointers, not by the ids the ring is sorted by; the original
// does the same. Whichever side is shorter is moved.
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

#include "monolib/math/CVec3.hpp"

inline bool isShortRange() { return gmShortRangeTimer > ml::epsilon; }
extern float sEneReleaseR;
extern float sEneDispR;
extern float sNpcReleaseR;
extern float sEneReleaseH;

cf::CfObject* gmFirstObject();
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
inline u16 cf::CfPopManager::getLoadState() { return sPopLoadState; }
inline u16 gmGetMapId() { return gmMapId; }
inline u16 gmGetAreaId() { return gmAreaId; }
inline void dropManagerFlags(int mask) { gmManagerFlags.reset(mask); }

cf::CfObject* nextLiveObject(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void clearFixStrBuf(ml::FixStr<64>* str);
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count);

void removeFromList(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key);

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
class CScn;

extern float sCurEneDispR;
extern float sCurEneDispRSq;
extern float sCurNpcReleaseRSq;

int cmpSortValue(const SortEntry& a, const SortEntry& b);

#include "kyoshin/cf/object/CBattleState.hpp"
#include "monolib/scn/ICulling.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"
class CfCamEventManager;

bool isInDispRange(int lowLimit, float range, const ml::CVec3& posA, const ml::CVec3& posB, int isEnemy, int isFar,
                   float* outDist, u8* outBlocked);

// Manager list / pool helpers (this unit).
void addToList(reslist<cf::CfObject*>* list, cf::CfObject* obj);
namespace cf { class CfObjectTbox; }
#endif
