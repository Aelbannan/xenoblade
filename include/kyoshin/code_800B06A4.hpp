#ifndef KYOSHIN_CODE_800B06A4_HPP
#define KYOSHIN_CODE_800B06A4_HPP
#include "kyoshin/cf/CfSpawnRecord.hpp"
#include "kyoshin/cf/CPartsChange.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/cf/CfCamUtil.hpp"
#include <types.h>
#include "kyoshin/cf/CBattleManager.hpp"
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
void CfObjectMap_refreshRegion(void* obj);
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/IFactoryEvent.hpp"

namespace cf {
class CfMapItemManager;
class CfMapMineManager;
// One treasure-box record (0x1C). The CVec3 member's user ctor makes the
// pool array a cookie'd __construct_new_array (retail allocTboxPool).
struct TboxInfo {
    u32 field_00;
    ml::CVec3 field_04;
    float field_10;
    u32 field_14;
    u16 field_18;
    u8 field_1A;
    u8 field_1B;
};
class CfObjectActor;
}


// NOTE: the reslist member destructors are invoked through proper member
// syntax in ~UnkClass_805764CC so MWCC emits the exact retail flat symbols:
//   reslist<cf::IFactoryEvent*> -> __dt__30reslist<PQ22cf13IFactoryEvent>Fv (local)
//   reslist<cf::TboxInfo>       -> __dt__23reslist<Q22cf8TboxInfo>Fv (local)
//   reslist<cf::CfObject*>      -> real template (weak copies kept in CTaskGame.cpp)
class UnkClass_800B0AD8;
#include "monolib/util/FixStr.hpp"
#include "monolib/util/reslist.hpp"


class UnkClass_800B0AD8 {
public:
    UnkClass_800B0AD8();
    ~UnkClass_800B0AD8();
    void clearCounters();
    u32 getCount();
    u32 workBufSize();
    cf::CfObject** getRingElem(u32 index);
    union {
        cf::CfObject* mRing[0x2BE]; // 0x000 sorted ring storage (unkAF8 points here)
        struct {
            u8 unk0[0x4C];
            // name-guess: offset-named members (local to this object, which is
            // embedded at UnkClass_805764CC+0x20); the retail-named owner accessors
            // (get_u32_74, getPtr_1A8, set_float_730, ...) add 0x20.
            u32 field_0x4C;
            u32 field_0x50;
            u32 field_0x54;
            u8 unk58[0x78 - 0x58];
            u32 field_0x78;
            u8 unk7C[0x188 - 0x7C];
            u8 field_0x188;
            u8 unk189[0x360 - 0x189];
            u32 field_0x360;
            u8 unk364[0x600 - 0x364];
            u32 field_0x600;
            u8 unk604[0x6E0 - 0x604];
            u32 field_0x6E0;            // append/clear counter
            u8 unk6E4[0x700 - 0x6E4];
            u32 field_0x700;
            u8 unk704[0x710 - 0x704];
            float field_0x710;
            u32 field_0x714;
            u16 field_0x718;
            u8 field_0x71A;
            u8 field_0x71B;
            u8 unk71C[0xAF8 - 0x71C];
        };
    };
    cf::CfObject** unkAF8;
    u32 unkAFC;
    u32 unkB00;
    u32 unkB04;
};
struct SpeedSortBuffer;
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

    UnkClass_800B0AD8 field_0x20;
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
    u16 field_0xD10;    // 0xD10
};

// Imports used by walkListByItemId / func_800B7214 (retail symbol names).
u32 getGlobalU32_40F4();

// Selection-sort entry: 8-byte {pointer, sort-value} pair.
// The value is accessed both as float (comparators/copies) and as a raw word
// (the sort's swap moves it through GPRs), hence the union.
union SortEntryValue {
    float mValue;    // +0x04
    u32 mWord;       // +0x04
};

struct SortEntry {
    void* mPointer;       // +0x00
    SortEntryValue mValue; // +0x04
};
typedef int (*SortEntryCompare)(SortEntry*, SortEntry*);

// Float-field view of SortEntry: retail's swap copies route the value word
// through lfs/stfs (float view), which the union-typed field does not
// reproduce.
struct SortEntryF {
    cf::CfObject* mPointer; // +0x00
    float mValue;   // +0x04
};

// Stack scratch owned by tickSpeedPass: 0xE0 eight-byte records followed by
// the count at +0x700. A real local object with named members.
struct SpeedSortRecord {
    cf::CfObject* mId; // +0x00
    float mValue;      // +0x04
};
struct SpeedSortBuffer {
    SpeedSortRecord mRecords[0xE0];  // 0x000..0x6FF
    int mCount;                      // 0x700
    void clear_700();
};

// Stack dedup list of object keys built by the speed pass (count at +0x380).
struct SpeedIdBuffer {
    u32 mItems[0xE0];  // 0x000..0x37F
    u32 mCount;        // 0x380
    void clear_380();
    u32 get_u32_380();
};
void pushWordToBuf(SpeedIdBuffer* buf, const u32* val);

// --- batch targets: introsort family / ring buffer (us-800b58a8 etc.) ---
// The sort helpers take the comparator by reference: every call loads the
// function word through the argument pointer (lwz r12,0(rN); bctrl), and the
// plain-pointer driver qsortEntries passes its parameter's home slot.
void qsortEntriesIndirect(void** first, void** last, SortEntryCompare& cmp);
s32 removeRingEntry(UnkClass_800B0AD8* ring, cf::CfObject** itemPtr);

// Pivot-jitter statics rotated by the sort drivers (retail .data).
extern int sQsortDirectPivotJitter;
extern int sQsortIndirectPivotJitter;


// Global factory-manager singleton defined in this TU (retail getInstance__Fv).
UnkClass_805764CC* getInstance();
// Retail plain-C work-address lookup (canonical spelling from the definition).

// Globals used by func_800B8FC4.
extern u32 gmPauseFlags;

// ml::CVec3 static zero (retail symbol zero__Q22ml5CVec3).
#include "monolib/math/CVec3.hpp"

// CfGameManager imports (retail mangled names).
// Imports used by func_800B7AF0.

// Imports used by func_800B20B4 (retail symbol names).
void cfResNopValueSink(u32 value);
int scaleAboveZero();
extern float sTboxBaseReslistSize;
extern float sFactoryEventReslistSize;
extern float sFactoryEventBaseReslistSize;
extern float sTboxReslistSize;

// BDAT table/row globals used by func_800B06C8 (see CfBdat.cpp).
extern u32 gCurFldMapRow;
// getBdatStringColumnValue comes from kyoshin/plugin/ocBdat.hpp via the
// include chain (canonical u32(void*, const char*, s32) decl).

// u32 word-pair / f64 view for MWCC's 0x43300000 unsigned->float conversion
// (CfObjectImplMove.hpp convention).
union B6C8F64Conv {
    u32 w[2];
    f64 d;
};

// Object type-id / trigger helpers (CfObjectMove.cpp).
u16 CfObjectMove_getSubB0FieldC(void* obj);

// Circular object-list accessors (defined in this unit's retail span).
cf::CfObject* resetMgrReslist();
void gflagNandMask(int mask);
void gmCallInit1954();
cf::CfObjectMap* gmSpawnAfterAA2(u32 first, u32 second);

// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
unsigned long gflagTestBit6();
s32 gflagHasMask(u32 mask);
cf::CfObject* reslistFindObj(reslist<cf::CfObject*>* list, cf::CfObject* obj);
void gflagClearMask(int mask);
void clearFixStrBuf(void* dst);
extern "C" void __dt__800B18CC(reslist<cf::CfObject*>* list);
// Enum-list holder helpers (cf::CfObjEnumList) used by func_800B98C8.
// startEnumObjects/getObjectIdAt are cf::CfObjEnumList members (CfObjectEnumList.hpp);
// the dynamic_cast uses the compiler-emitted RTTI.
unsigned long CfRes_getAllocHandle();
// CfRes.cpp import (retail exports the unmangled name).
void allocFactoryPool(reslist<cf::CfObject*>* list, unsigned long count);

// --- imports for func_800B655C (us-800b6e58) ---
// Returns the raw flag word so callers can use the value-context !=0 idiom.
void CfObjectMove_setRegionAttached(void* data, int flag);
// cfCam_queryVoxArts -> cf::CfObjectActor::queryVoxArts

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
SortEntryF* sortBufIdentity(void* buf);
SortEntryF* sortBufEnd(void* buf);
u32* sortBufAt(void* it, u32 index);
int cmpFloatAt4(const void* a, const void* b);
void qsortEntries(void** first, void** last, int (*cmp)(const void*, const void*));
void* testCamBit15(void* p);
unsigned short getGlobalU16_4314();
u32 getObjField70(void* obj);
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

u32 checkAudibleDistance(int modeY, float scale, const nw4r::math::VEC3* posA,
                             const nw4r::math::VEC3* posB, int modeNear, int modeScale,
                             float* outDist, u8* outHit);
u32 call47A8flag1(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);
u32 call47A8flag0(f32 scale, const ml::CVec3* posA, const ml::CVec3* posB, int modeNear, int modeScale, f32* outDist, u8* outHit);

// --- imports for func_800B5994 dispatch (retail symbol names) ---
void emitSpeedEvent(SpeedSortBuffer* buf, const SpeedSortRecord& rec);
// Game heap handle query (defined in CfRes.cpp).
u32 CfRes_getHeapHandle();

// Manager list / pool helpers (this unit).
void allocTboxEntry(reslist<cf::TboxInfo>* list, cf::TboxInfo* src);
void insertSortTriple(SortEntry* a, SortEntry* b, SortEntry* c, SortEntryCompare& compare);
void selectSortEntries(SortEntry* start, SortEntry* end, SortEntryCompare& compare);
void poolInsertThunk(reslist<cf::CfObject*>* list, cf::CfObject* obj);
namespace cf { class CfObjectTbox; }
void setObjField720(cf::CfObjectTbox* obj, u32 val);
#endif
