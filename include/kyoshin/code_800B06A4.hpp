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

// name-guess: the manager's objects, sorted by actor id (field_0x74).
typedef mtl::fixed_ring<cf::CfObject*, 0x2BE> ObjectRing;

// Unlink every node (freeing it) and close the ring; unlike clearList the
// sentinel's mPrev is left as is. Retail emits the copy among the weak ones of
// clearAllReslists, its only caller.
inline void clearReslistLinks(reslist<cf::CfObject*>* list) {
    _reslist_node<cf::CfObject*>* node = list->mStartNodePtr->mNext;
    while (node != list->mStartNodePtr) {
        _reslist_node<cf::CfObject*>* cur = node;
        node = node->mNext;
        list->freeNode(cur);
    }
    list->mStartNodePtr->mNext = list->mStartNodePtr;
}

// Sort record of the speed pass: 8-byte {object, weight} pair, ordered by
// weight (cmpFloatAt4). The swaps copy the weight through lfs/stfs.
struct SortEntry {
    cf::CfObject* mPointer; // +0x00
    float mValue;           // +0x04
};

// Scratch list of the speed pass (tickSpeedPass).
typedef fixvector<SortEntry, 0xE0> SpeedSortBuffer;

class UnkClass_805764CC {
public:
    reslist<cf::CfObject*> mObjList; // 0x00 (retail member: ~ passes -1)
    UnkClass_805764CC();
    ~UnkClass_805764CC();
    static UnkClass_805764CC* getInstance();
    // Factory-event registry (the IFactoryEvent pool list at 0xC80).
    void registerFactoryEvent(cf::IFactoryEvent* event);
    void unlinkFactoryById(cf::IFactoryEvent* event);
    cf::CfObject* spawnMaskedObject(u32 mask,
                    const CfSpawnRecord* payload, cf::CfObjectImpl* impl);
    void notifyObjCA0D48();
    void notifyObjCA0810();
    void setTrackedTarget(cf::CfObject* target, int flag, float value);
    void teardownGameMgr();
    void removeManagedObject(cf::CfObject* obj);
    void buildSingleton();
    void gatherSpeedEntries(cf::CfObjectMove* anchor, reslist<cf::CfObject*>* list,
                   SpeedSortBuffer* listSrc, float speed);
    void applyProximitySpeed(cf::CfObject* partner,
                              reslist<cf::CfObject*>* list, int flag, float limit);
    void ensureFactoryPool();
    void resetSubManagers();
    void notifyObjCA0(u32 id);
    void setCA0ScaleFloat();
    void tickPadSubobjects();
    void releasePadObjects();
    void notifyObjCFCccc();
    void notifyObjCFC5b4();
    void notifyObjCAC();
    void tickMineSubobject();
    void walkReslistByMask(u32 mask);
    void resetTboxThenMask();
    void walkReslistByType(u32 value);
    void walkReslistByName(const char* name);
    void rebuildReslistC28();
    void clearAllReslists();
    void tickSpeedPass(cf::CfObjectMove* arg);
    void syncPlayerSubMgr();
    cf::CfObject* findWorkById(int id);
    void factoryEventNopA();
    void factoryEventNopB();
    void fileObjIntoReslist(cf::CfObject* obj);
    void reloadMatchingItems(reslist<cf::CfObject*>* list);
    void processSortedBuffer(SpeedSortBuffer* buf);
    void tickObjectLists(cf::CfObjectMove* arg, int other);
    u32 fileObjectIntoPools(cf::CfObject* obj);
    s32 scanAcquireTarget(cf::CfObjectMove* arg);
    void fillReslistC28(int id);

    ObjectRing field_0x20;
    reslist<cf::CfObject*> field_0xB28;
    reslist<cf::CfObject*> field_0xB48;
    reslist<cf::CfObject*> field_0xB68;
    reslist<cf::CfObject*> field_0xB88;
    reslist<cf::CfObject*> field_0xBA8;
    reslist<cf::CfObject*> field_0xBC8;
    reslist<cf::CfObject*> field_0xBE8;
    reslist<cf::CfObject*> field_0xC08;
    reslist<cf::CfObject*> field_0xC28;
    reslist<cf::TboxInfo> field_0xC48;      // 0xC48 (0x38 bytes)
    reslist<cf::IFactoryEvent*> field_0xC80;
    cf::CPartsChangeMan* field_0xCA0;
    cf::CfMapItemManager* mMapItemManager;    // 0xCA4
    cf::CfMapItemManager* mValueItemManager;  // 0xCA8 (a cf::CfValueItemManager)
    cf::CfMapMineManager* field_0xCAC;
    ml::FixStr<64> field_0xCB0;
    u32 field_0xCF4;
    float field_0xCF8;
    CGimmickGlobal* field_0xCFC;
    cf::CfHikariItemManager* field_0xD00;
    u32 field_0xD04;
    u32 field_0xD08;    // 0xD08..0xD0B
    u16 _pad_D0C;       // 0xD0C..0xD0D
    u16 field_0xD0E;    // 0xD0E
    s16 field_0xD10;    // 0xD10
};

// Helpers of the object ring. Templates: retail emits their copies among the template ones.
// Sorted insertion into the circular buffer. A new largest sort key (field_0x74)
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
    if ((*item_ptr)->get_u32_74() >= ring->mArrayPtr[(ring->mFront + ring->mSize - 1) % ring->mCapacity]->get_u32_74()) {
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

// Globals used by func_800B8FC4.

// ml::CVec3 static zero (retail symbol zero__Q22ml5CVec3).
#include "monolib/math/CVec3.hpp"

// CfGameManager imports (retail mangled names).
// Imports used by func_800B7AF0.

// Imports used by func_800B20B4 (retail symbol names).
void cfResNopValueSink(u32 value);
inline int scaleAboveZero() { return gmFieldCountdown > ml::epsilon; }
extern float sTboxBaseReslistSize;
extern float sFactoryEventReslistSize;
extern float sFactoryEventBaseReslistSize;
extern float sTboxReslistSize;

// BDAT table/row globals used by func_800B06C8 (see CfBdat.cpp).
// getBdatStringColumnValue comes from kyoshin/plugin/ocBdat.hpp via the
// include chain (canonical u32(void*, const char*, s32) decl).

// Object type-id / trigger helpers (CfObjectMove.cpp).
u16 CfObjectMove_getSubB0FieldC(void* obj);

// Circular object-list accessors (defined in this unit's retail span).
cf::CfObject* resetMgrReslist();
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
inline u16 getGlobalU16_3E42() { return gmGlobalFlag42; }
inline u16 getGlobalU16_3E44() { return gmGlobalFlag44; }
inline void gflagNandMask(int mask) { gEventSequenceFlags.reset(mask); }
void gmCallInit1954();
cf::CfObjectMap* gmSpawnAfterAA2(u32 first, u32 second);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
cf::CfObject* reslistFindObj(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void clearFixStrBuf(ml::FixStr<64>* str);
// Enum-list holder helpers (cf::CfObjEnumList) used by func_800B98C8.
// startEnumObjects/getObjectIdAt are cf::CfObjEnumList members (CfObjectEnumList.hpp);
// the dynamic_cast uses the compiler-emitted RTTI.
unsigned long CfRes_getAllocHandle();
// CfRes.cpp import (retail exports the unmangled name).
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count);

// --- imports for func_800B655C (us-800b6e58) ---
// Returns the raw flag word so callers can use the value-context !=0 idiom.
void CfObjectMove_setRegionAttached(void* data, int flag);

// --- imports for fileObjIntoReslist (us-800b4a1c) ---
void unlinkMatchingNode(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void unlinkNodesByKey(reslist<cf::CfObject*>* list, cf::CfObject* const& key);

// --- imports for func_800B83AC (us-800b8cc8) ---

#include "kyoshin/cf/CtrlObjectParamSymbols.hpp"
// func_80174C98 is owned by kyoshin/cf/CfMapItemManager.hpp.
class CScn;
CScn* CfRes_getScene();

// --- imports for scanTboxByXY (us-800b7d30) ---
extern float sReslistGaugeA;
extern float sReslistGaugeASq;
extern float sReslistGaugeBSq;

// --- batch targets: us-800b5680 / us-800b4e9c / us-800b19ec / us-800b1e70 / us-800b9678 ---

// Scratch entry-array accessors over the temp buffer built by func_800B5994
// (retail names; begin/end/iterator primitives used by func_800B4D84).
int cmpFloatAt4(const SortEntry& a, const SortEntry& b);
void CfRes_callFunc_68078();

// Extra list heads / misc imports for probeReadyLists / func_800B1120.
void CfRes_initResEntries(u32 arg);
void CfRes_initTblEntries(u32 arg);
void CfRes_decResRefByHandle(int handle);
void CfRes_decTblRefByIdx(int idx);
int CfRes_hasTblHandle(int handle);
int CfRes_registerTblHandle(int handle);
void CfRes_runUpdatePipeline();
void setFieldD08Hi(UnkClass_805764CC* mgr);

// Factory-event queue iterator primitives (retail names).

// Sub-object ctors/dtors driven by func_800B1120 / teardownGameMgr.
void CfRes_callFunc_68254();

// --- batch targets: us-800b71a4 / us-800b50a4 / us-800b8e40 / us-800b4354 / us-800b379c ---
// Runtime-tuned globals.
extern float sReslistGaugeB;

// Imports used by the batch targets (retail symbol names).
// C++ linkage so MWCC emits the retail-mangled isGlobalCamFlagSet__Fi reloc.

void refreshCamItems(UnkClass_805764CC* mgr);
#include "kyoshin/cf/object/CBattleState.hpp"
#include "monolib/scn/ICulling.hpp"
#include "kyoshin/cf/CfMapEffectManager.hpp"
#include "kyoshin/ObjListAccess.hpp"
class CfCamEventManager;

u32 checkAudibleDistance(int modeY, float scale, const ml::CVec3& posA,
                             const ml::CVec3& posB, int modeNear, int modeScale,
                             float* outDist, u8* outHit);
u32 call47A8flag1(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
u32 call47A8flag0(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);

// --- imports for func_800B5994 dispatch (retail symbol names) ---
// Game heap handle query (defined in CfRes.cpp).
u32 CfRes_getHeapHandle();

// Manager list / pool helpers (this unit).
void allocTboxEntry(reslist<cf::TboxInfo>* list, cf::TboxInfo* src);
void poolInsertThunk(reslist<cf::CfObject*>* list, cf::CfObject* obj);
namespace cf { class CfObjectTbox; }
#endif
