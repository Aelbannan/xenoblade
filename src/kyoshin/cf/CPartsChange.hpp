#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "monolib/util/reslist.hpp"

class CScnItemModel;
namespace cf { class CfObjectActor; class CfObjectEne; class CPartsChangeMan; }

// Queue a parts-change spawn for `id` into `slot` (CPartsChange.cpp).
s32 CPartsChange_SubmitSpawnRequest(u32 id, u16 slot);
// Drop an enemy from the live manager (`flags` is unused; callers pass 1).
void CPartsChange_TeardownContainer(cf::CfObjectEne* ene, int flags);
// Run the pending collection update for a ready enemy, then drop it from the
// live manager (CPartsChange.cpp).
void CPartsChange_ResetBattleEntry(cf::CfObjectEne* ene, u32 a, u32 b);
// The live manager (spPartsActorTable).
cf::CPartsChangeMan* CPartsChange_GetActorTable();
// Landmark lookups (CMenuSymbolMark, CFloorMap, CMiniMap) walk mElems[0..mElemCount).
cf::CPartsChangeMan* CPartsChange_GetLandmarkTable();
// Clear the "fired" state of the element with this id.
void CPartsChange_FireIdEffect(u32 id);
// Arm and dispatch the element with this id; whether one matched.
int CPartsChange_SpawnById(u32 id);
// Clear the element timer of a flagged enemy's spawn record.
void CPartsChange_ClearElemTimerForObj(cf::CfObjectEne* ene);
// Reload-parameter gate for a spawn slot (1..4) and the row's flag byte.
int CPartsChange_CheckReloadGate(s32 slotId, u32 flags);
struct BdatFileData;

// One spawn-point record of the parts-change manager (0x4C bytes): its
// position, reload radius and flag words, filled from a BDAT row.
struct CfPartsElem4C {
    void SetFlag400(int enable);
    u32 TestFlag400();
    u32 TestFlag8();
    void reseedTimer();
    void releaseMember(cf::CfObjectActor* actor, bool engaged);

    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ f32 mRadius;
    /* 0x10 */ f32 field_10;
    /* 0x14 */ f32 field_14;
    /* 0x18 */ f32 field_18;
    /* 0x1C */ u16 field_1C;
    /* 0x1E */ u16 field_1E;
    /* 0x20 */ u16 field_20;
    /* 0x22 */ u16 field_22;
    /* 0x24 */ u8 mFlags24;
    /* 0x25 */ u8 field_25;
    /* 0x26 */ u8 field_26;
    /* 0x27 */ u8 field_27[9];
    /* 0x30 */ u8 field_30[9];
    /* 0x39 */ u8 field_39[9];
    /* 0x42 */ u8 field_42[9];
};

namespace cf {
// A record inside the reload radius, with its squared distance (the sort key
// of the near list).
struct CfPartyInfoSortKey {
    /* 0x00 */ CfPartsElem4C* mElem;
    /* 0x04 */ f32 mDistSq;
};
} // namespace cf

namespace cf {

class CfObjectEne;
class CfObjectActor;

class CPartsChange {
public:
    CPartsChange();
    virtual ~CPartsChange();
    void ResolveSlotNames(u8 flag, CScnItemModel* src);
    void notifySlotStates();
    void SyncSlotState(u32 idx, int flag);

    /* 0x04 */ u8 mField04;
    /* 0x08 */ CScnItemModel* mField08;  // model whose node names carry the "_pppNN" slots
    /* 0x0C */ u8 mData[0x20];
    /* 0x2C */ u8 mField2C;
};

// Spawn-placement record (0x30, stack-local in its users) filled by InitRecord;
// ComputeSpawnPose places one spawn around mPos. The name is ours.
struct CfSpawnPose {
    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ s32 field_0C;
    /* 0x10 */ u32 field_10;
    /* 0x14 */ s32 field_14;
    /* 0x18 */ f32 field_18;
    /* 0x1C */ f32 field_1C;
    /* 0x20 */ f32 field_20;
    /* 0x24 */ f32 field_24;
    /* 0x28 */ f32 field_28;
    /* 0x2C */ u8 field_2C;
    /* 0x2D */ u8 field_2D;
    /* 0x2E */ u8 field_2E;

    void SetField2D(u8 val);
    void InitRecord(const ml::CVec3* pos, float f1, int poseIdx, int count, float f2, float f3);

    // Run the spawn-pose routine field_0C selects (member-pointer table).
    int ComputeSpawnPose(ml::CVec3* out);

    // Spawn-pose routines (picked by field_0C through a member-pointer table):
    // each places `out` around mPos and then settles it on the ground.
    int CopyHeaderAndLoad(ml::CVec3* out);
    int ComputeSpawnPoseModulo(ml::CVec3* out);
    int ComputeSpawnPoseA(ml::CVec3* out);
    int ComputeSpawnPoseDirect(ml::CVec3* out);
    int ComputeSpawnPoseB(ml::CVec3* out);
    int ComputeSpawnPoseC(ml::CVec3* out);
    int ComputeSpawnPoseD(ml::CVec3* out);
    int ComputeSpawnPoseStaggered(ml::CVec3* out);
    int ComputeSpawnPoseFull(ml::CVec3* out);
    int ProbePartyCollisions(ml::CVec3* pos);
};

// One live enemy party (0xA4): up to 16 member object ids plus its serial
// (+0x94) and state words. Named by the retail RTTI string of the manager's
// list, "reslist<cf::CfPartyInfo *>", which holds pointers to these slots.
struct CfPartyInfo {
    u32 GetField94();
    u16 GetField9E();
    void SetField8C(float val);
    void reset();
    bool hasActor();
    CfObjectActor* ResolveLinkedObj();
    CfObjectActor* GetEnemySlotAt(u32 idx);
    u32 GetSlotEntryAt(unsigned long idx);  // object id of slot idx
    int FindVoiceIndex(u32 key);
    int RegisterEntry(CfObjectEne* obj, u32 row, u32 flags);
    int UnregisterEntry(CfObjectActor* obj);
    int HasAnyEntry();
    void ResolveSlotReplayIds();
    void Init();  // out-of-line reset()

    /* 0x00 */ u32 mSlots[16][2];
    /* 0x80 */ u8 mPad80[0xC];
    /* 0x8C */ f32 mField8C;
    /* 0x90 */ f32 mField90;
    /* 0x94 */ u32 mField94;
    /* 0x98 */ u16 mField98;
    /* 0x9A */ u16 mField9A;
    /* 0x9C */ u8 mPad9C[2];
    /* 0x9E */ u16 mField9E;
    /* 0xA0 */ u16 mFieldA0;
    /* 0xA2 */ s16 mFieldA2;
};

class CPartsChangeMan {
public:
    CPartsChangeMan();
    ~CPartsChangeMan();

    CfPartyInfo* AcquireWorkSlot(u16 id);
    CfPartyInfo* DispatchChangeRecord(CfPartsElem4C* elem, u8* outSpawned, int force);
    void DispatchChangeList();
    void FlushChangeList();
    void LoadBdatTables();
    void CheckPlayerReload(const ml::CVec3* pos, f32 radius);
    int FindActorForFileEvent();
    void UpdateElemSpeeds();
    void UpdatePartyState(f32 radius);
    void RebuildPartyTable(f32 radius);
    CfPartsElem4C* findElemById(u32 id);
    CfPartsElem4C* FindEntryById(u32 id);  // out-of-line findElemById
    void ResolveActorEntry(u32 id);
    CfPartyInfo* findWorkSlot(u32 id);
    CfPartyInfo* FindActorById(u32 id);
    CfObjectActor* FindActorByObj(CfObjectEne* obj);
    CfPartsElem4C* FindPartsElem(CfObjectActor* obj);
    void InitChangeRecord(u32 id);
    CfObjectEne* SpawnEnemy(u16 id, u16 row, u16 group, CfPartsElem4C* elem);
    CfPartsElem4C* findActorElem(CfObjectActor* actor);
    void RemoveBattleEntry(CfObjectActor* obj);
    void ReleaseEntryWithDrop(CfObjectActor* obj, int silent, int dropEnabled);

    // Spawn-row gates read from the BDAT row (quest step and scenario window).
    static bool isQuestStepOk(BdatFileData* bdat, u16 row);
    static bool inScenarioWindow(BdatFileData* bdat, u16 row);
    static bool isRowActive(BdatFileData* bdat, u16 row);
    // Whether a drop box with this id is already out (TboxInfo list scan).
    static bool isDropBoxSpawned(u32 id);

    /* 0x0000 */ CfPartsElem4C mElems[0x200];
    /* 0x9800 */ u32 mElemCount;
    /* 0x9804 */ CfPartyInfoSortKey mNear[0x200];
    /* 0xA804 */ u32 mNearCount;
    /* 0xA808 */ reslist<CfPartyInfo*> mPartyList;
    /* 0xA828 */ CfPartyInfo mWork[16];
    /* 0xB268 */ f32 mFieldB268;
    /* 0xB26C */ f32 mFieldB26C;
    /* 0xB270 */ u16 mFieldB270;
    /* 0xB272 */ u16 mFieldB272;
    /* 0xB274 */ u16 mFieldB274;
    /* 0xB276 */ s16 mFieldB276;
    /* 0xB278 */ u16 mFieldB278;
};

} // namespace cf

// The live manager (null when none is loaded).
extern cf::CPartsChangeMan* spPartsActorTable;
// Second registration of the live manager (read by CPartsChange_GetLandmarkTable).
extern cf::CPartsChangeMan* spPartsLandmarkTable;

namespace cf {

// Vtable-slot view on the CPartsChange manager object. With -RTTI the two-word
// header shifts declared slot index N to vtable offset (N+2)*4, so index 173
// lands on 0x2bc -- the slot retail reads in CPartsChange_ResetBattleEntry.
// Only pure virtuals, so no vtable is emitted by this unit.
class CPartsChangeDevView {
public:
    virtual void v000() = 0;
    virtual void v001() = 0;
    virtual void v002() = 0;
    virtual void v003() = 0;
    virtual void v004() = 0;
    virtual void v005() = 0;
    virtual void v006() = 0;
    virtual void v007() = 0;
    virtual void v008() = 0;
    virtual void v009() = 0;
    virtual void v010() = 0;
    virtual void v011() = 0;
    virtual void v012() = 0;
    virtual void v013() = 0;
    virtual void v014() = 0;
    virtual void v015() = 0;
    virtual void v016() = 0;
    virtual void v017() = 0;
    virtual void v018() = 0;
    virtual void v019() = 0;
    virtual void v020() = 0;
    virtual void v021() = 0;
    virtual void v022() = 0;
    virtual void v023() = 0;
    virtual void v024() = 0;
    virtual void v025() = 0;
    virtual void v026() = 0;
    virtual void v027() = 0;
    virtual void v028() = 0;
    virtual void v029() = 0;
    virtual void v030() = 0;
    virtual void v031() = 0;
    virtual void v032() = 0;
    virtual void v033() = 0;
    virtual void v034() = 0;
    virtual void v035() = 0;
    virtual void v036() = 0;
    virtual void mAt9C(f32* v) = 0;   // index 37 -> vtable 0x94
    virtual void v038() = 0;
    virtual void v039() = 0;
    virtual void mAtA8(int arg) = 0;   // index 40 -> vtable 0xa8
    virtual void* mAtAC() = 0;   // index 41 -> vtable 0xac
    virtual void v042() = 0;
    virtual void v043() = 0;
    virtual void v044() = 0;
    virtual void v045() = 0;
    virtual void v046() = 0;
    virtual void mAtC4(f32 v) = 0;   // index 47 -> vtable 0xBC
    virtual void v048() = 0;
    virtual void v049() = 0;
    virtual void v050() = 0;
    virtual void v051() = 0;
    virtual void v052() = 0;
    virtual void mAtDC(f32 v) = 0;   // index 53 -> vtable 0xD4
    virtual f32 mAtE0() = 0;   // index 54 -> vtable 0xe0
    virtual void v055() = 0;
    virtual void v056() = 0;
    virtual void v057() = 0;
    virtual void v058() = 0;
    virtual void v059() = 0;
    virtual void v060() = 0;
    virtual void v061() = 0;
    virtual void v062() = 0;
    virtual void v063() = 0;
    virtual void v064() = 0;
    virtual void v065() = 0;
    virtual void v066() = 0;
    virtual void v067() = 0;
    virtual void v068() = 0;
    virtual void v069() = 0;
    virtual void v070() = 0;
    virtual void v071() = 0;
    virtual void v072() = 0;
    virtual void v073() = 0;
    virtual void v074() = 0;
    virtual void v075() = 0;
    virtual void v076() = 0;
    virtual void v077() = 0;
    virtual void v078() = 0;
    virtual void v079() = 0;
    virtual void v080() = 0;
    virtual void v081() = 0;
    virtual void v082() = 0;
    virtual void v083() = 0;
    virtual void v084() = 0;
    virtual void v085() = 0;
    virtual void v086() = 0;
    virtual void v087() = 0;
    virtual void v088() = 0;
    virtual void v089() = 0;
    virtual void v090() = 0;
    virtual void v091() = 0;
    virtual void v092() = 0;
    virtual void v093() = 0;
    virtual void v094() = 0;
    virtual void v095() = 0;
    virtual void v096() = 0;
    virtual void v097() = 0;
    virtual void v098() = 0;
    virtual void v099() = 0;
    virtual void v100() = 0;
    virtual void v101() = 0;
    virtual void v102() = 0;
    virtual void v103() = 0;
    virtual void v104() = 0;
    virtual void v105() = 0;
    virtual void v106() = 0;
    virtual void v107() = 0;
    virtual void v108() = 0;
    virtual void v109() = 0;
    virtual void v110() = 0;
    virtual void v111() = 0;
    virtual void v112() = 0;
    virtual void v113() = 0;
    virtual void v114() = 0;
    virtual void v115() = 0;
    virtual void v116() = 0;
    virtual void v117() = 0;
    virtual void v118() = 0;
    virtual void v119() = 0;
    virtual void v120() = 0;
    virtual void v121() = 0;
    virtual void v122() = 0;
    virtual void v123() = 0;
    virtual void v124() = 0;
    virtual void v125() = 0;
    virtual void v126() = 0;
    virtual void v127() = 0;
    virtual void v128() = 0;
    virtual void v129() = 0;
    virtual void v130() = 0;
    virtual void v131() = 0;
    virtual void v132() = 0;
    virtual void v133() = 0;
    virtual void v134() = 0;
    virtual void v135() = 0;
    virtual void v136() = 0;
    virtual void v137() = 0;
    virtual void v138() = 0;
    virtual void v139() = 0;
    virtual void v140() = 0;
    virtual void v141() = 0;
    virtual void v142() = 0;
    virtual void v143() = 0;
    virtual void v144() = 0;
    virtual void v145() = 0;
    virtual void v146() = 0;
    virtual void v147() = 0;
    virtual void v148() = 0;
    virtual void v149() = 0;
    virtual void v150() = 0;
    virtual void v151() = 0;
    virtual void v152() = 0;
    virtual void v153() = 0;
    virtual void v154() = 0;
    virtual void v155() = 0;
    virtual void v156() = 0;
    virtual void v157() = 0;
    virtual void v158() = 0;
    virtual void v159() = 0;
    virtual void v160() = 0;
    virtual void v161() = 0;
    virtual void v162() = 0;
    virtual void v163() = 0;
    virtual void v164() = 0;
    virtual void v165() = 0;
    virtual void v166() = 0;
    virtual void v167() = 0;
    virtual void v168() = 0;
    virtual void v169() = 0;
    virtual void v170() = 0;
    virtual void v171() = 0;
    virtual void v172() = 0;
    virtual int mAt2BC() = 0;   // index 173 -> vtable 0x2bc
};

} // namespace cf

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
void CPartsChange_SetLoadFlag(int arg);
