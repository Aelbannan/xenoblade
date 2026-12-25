#ifndef KYOSHIN_CODE_800B06A4_HPP
#define KYOSHIN_CODE_800B06A4_HPP
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include <functional>
#include "kyoshin/cf/CBattleManager.hpp"
#include "kyoshin/cf/CfBdat.hpp"
#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "kyoshin/code_801F3BE0.hpp"  // CGimmickGlobal, getUnk80664658, Gim* (owner)
#include "kyoshin/cf/CfCamSymbols.hpp"
// Unmangled retail symbols called by code_800B06A4.cpp.
namespace cf { class CfObjectPc; }
namespace cf { class CfObjectMove; }
namespace cf { class CPartsChangeMan; }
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


// NOTE: the reslist member destructors are invoked through proper member
// syntax in ~UnkClass_805764CC so MWCC emits the exact retail flat symbols:
//   reslist<cf::IFactoryEvent*> -> __dt__30reslist<PQ22cf13IFactoryEvent>Fv (local)
//   reslist<cf::TboxInfo>       -> __dt__23reslist<Q22cf8TboxInfo>Fv (local)
//   reslist<cf::CfObject*>      -> real template (weak copies kept in CTaskGame.cpp)
#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"
#include "monolib/util/fixed_ring.hpp"
#include "kyoshin/util/fixvector.hpp"

// name-guess: the manager's objects, sorted by object id.
typedef mtl::fixed_ring<cf::CfObject*, 0x2BE> ObjectRing;

// Unlink every node (freeing it) and close the ring; unlike clearList the
// sentinel's mPrev is left as is. Retail emits the copy among the weak ones of
// removeAllObjects, its only caller.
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

// The object manager: creates, lists and removes every cf::CfObject. The class name is unknown.
// name-guess: members and methods named by use, except those the script commands setPopSheet, addPopID, setDispOffArea,
// clearTbox, delAttr and delEventArea call.
class UnkClass_805764CC {
public:
    reslist<cf::CfObject*> mObjList; // 0x00 all objects
    UnkClass_805764CC();
    ~UnkClass_805764CC();
    static UnkClass_805764CC* getInstance();
    // Listeners that are told about created and removed objects.
    void registerFactoryEvent(cf::IFactoryEvent* event);
    void unlinkFactoryById(cf::IFactoryEvent* event);
    cf::CfObject* createObject(u32 mask,
                    const CfSpawnRecord* payload, cf::CfObjectImpl* impl);
    void loadPopTable();
    void removePopEnemies();
    void setDispOffArea(cf::CfObject* target, int flag, float value);
    void termManager();
    void removeObject(cf::CfObject* obj);
    void initManager();
    void collectShownObjects(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   ShownObjectList* listSrc, float speed);
    void hideInArea(cf::CfObject* partner,
                              reslist<cf::CfObject*>* list, int flag, float limit);
    void ensureFactoryPool();
    void resetManagers();
    void addPopId(u32 id);
    void updatePopEnemies();
    void createMapItems();
    void pickUpMapItems();
    void createGimmicks();
    void updateGimmickGlobal();
    void updateMapMines();
    void scanMapMines();
    void removeByKind(u32 mask);
    void clearTbox();
    void removeAttrAreas(u32 value);
    void removeEventAreas(const char* name);
    void collectJumpAreas();
    void removeAllObjects();
    void updateDispRange(cf::CfObjectMove* arg);
    void updateManagers();
    cf::CfObject* findObject(int id);
    void factoryEventNopA();
    void factoryEventNopB();
    void removeFromLists(cf::CfObject* obj);
    void removeByPopTime(reslist<cf::CfObject*>* list);
    void loadNearestObjects(ShownObjectList* buf);
    void updateObjects(cf::CfObjectMove* arg, int other);
    u32 addToLists(cf::CfObject* obj);
    s32 updateAreas(cf::CfObjectMove* arg);
    void collectAttrAreas(int id);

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
    cf::CPartsChangeMan* mPartsChangeMan; // 0xCA0 enemy groups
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

// Helpers of the object ring. Templates: retail emits their copies among the template ones.
// Sorted insertion into the circular buffer. A new largest object id
// is appended; otherwise the insertion point is searched and the shorter side
// is shifted. The search compares the object pointers, not the sort keys: retail
// does the same.
// name-guess: ringLowerBound, a lower_bound over the ring (inlined in retail). Retail
// reads *item again on every step, as a comparator taking references does.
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

// Global factory-manager singleton defined in this TU (retail getInstance__Fv).
UnkClass_805764CC* getInstance();
// Retail plain-C work-address lookup (canonical spelling from the definition).


#include "monolib/math/CVec3.hpp"

void cfResNopValueSink(u32 value);
inline int isShortRange() { return gmShortRangeTimer > ml::epsilon; }
extern float sEneReleaseR;
extern float sEneDispR;
extern float sNpcReleaseR;
extern float sEneReleaseH;

cf::CfObject* gmFirstObject();
extern s16 sPartsChangeLoadState; // defined in CPartsChangeMan.cpp
// Inline readers and writers of the globals; retail emits each copy after its first caller
// (gflagHasMask right after gflagTestBit6, which therefore goes through it).
inline s32 gflagHasMask(u32 mask) { return gEventSequenceFlags.test(mask); }
inline u32 gflagTestBit6() { return gflagHasMask(0x40); }
inline void gflagSetOrClear(int mask, int on) {
    if (on != 0) {
        gEventSequenceFlags.set(mask);
    } else {
        gEventSequenceFlags.reset(mask);
    }
}
inline void gflagClearMask(int mask) { gEventSequenceFlags.reset(mask); }
inline void gflag_setBits(unsigned long flags) { gEventSequenceFlags.set(flags); }
inline void gflagClearAll() { gEventSequenceFlags.clear(); }
inline u32 getGlobalU32_40F4() { return (u32)::cf::CfBdat::spItmWpnListFileData; }
inline u16 getGlobalU16_4314() { return sPartsChangeLoadState; }
inline u16 getGlobalU16_3E42() { return gmMapId; }
inline u16 getGlobalU16_3E44() { return gmAreaId; }
inline void gflagNandMask(int mask) { gEventSequenceFlags.reset(mask); }
void gmRemoveAllObjects();
cf::CfObjectMap* gmCreateMap(u32 first, u32 second);

cf::CfObject* nextLiveObject(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void clearFixStrBuf(ml::FixStr<64>* str);
unsigned long CfRes_getAllocHandle();
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count);

void removeFromList(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key);

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
class CScn;
CScn* CfRes_getScene();

extern float sCurEneDispR;
extern float sCurEneDispRSq;
extern float sCurNpcReleaseRSq;

int cmpSortValue(const SortEntry& a, const SortEntry& b);
void CfRes_callFunc_68078();

void CfRes_initResEntries(u32 arg);
void CfRes_initTblEntries(u32 arg);
void CfRes_decResRefByHandle(int handle);
void CfRes_decTblRefByIdx(int idx);
int CfRes_hasTblHandle(int handle);
int CfRes_registerTblHandle(int handle);
void CfRes_runUpdatePipeline();
void resetObjectSerial(UnkClass_805764CC* mgr);

void CfRes_callFunc_68254();

extern float sCurEneReleaseH;

void updateDispOffArea(UnkClass_805764CC* mgr);
#include "kyoshin/cf/object/CBattleState.hpp"
#include "monolib/scn/ICulling.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"
class CfCamEventManager;

u32 isInDispRange(int modeY, float scale, const ml::CVec3& posA,
                             const ml::CVec3& posB, int modeNear, int modeScale,
                             float* outDist, u8* outHit);
u32 isInRangeLowY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
u32 isInRangeFullY(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);

u32 CfRes_getHeapHandle();

// Manager list / pool helpers (this unit).
void pushTboxInfo(reslist<cf::TboxInfo>* list, cf::TboxInfo* src);
void addToList(reslist<cf::CfObject*>* list, cf::CfObject* obj);
namespace cf { class CfObjectTbox; }
#endif
