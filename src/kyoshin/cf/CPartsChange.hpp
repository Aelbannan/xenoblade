#pragma once

#include <types.h>
#include <monolib/math/CVec3.hpp>
#include "monolib/util/reslist.hpp"
#include "kyoshin/util/fixvector.hpp"
#include <cstring>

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
// Landmark lookups (CMenuSymbolMark, CFloorMap, CMiniMap) walk mElems.
cf::CPartsChangeMan* CPartsChange_GetLandmarkTable();
// Clear the "fired" state of the element with this id.
void CPartsChange_FireIdEffect(u32 id);
// Arm and dispatch the element with this id; whether one matched.
int CPartsChange_SpawnById(u32 id);
// Clear the element timer of a flagged enemy's spawn record.
void CPartsChange_ClearElemTimerForObj(cf::CfObjectEne* ene);
// Reload-parameter gate for a spawn slot (1..4) and the row's flag byte.
int CPartsChange_CheckReloadGate(s32 slotId, u32 flags);
struct BdatHeader;

// One spawn-point record of the parts-change manager (0x4C bytes): its
// position, reload radius and flag words, filled from a BDAT row.
struct CfPartsElem4C {
    // An empty record for a BDAT row (position and radius are left to the caller).
    void init(u16 row, u16 flags) {
        field_10 = 0.0f;
        field_14 = 0.0f;
        field_18 = 0.0f;
        field_1C = row;
        field_1E = flags;
        field_22 = 0;
        field_25 = 0;
        field_26 = 0;
        memset(field_27, 0, 9);
        memset(field_30, 0, 9);
        memset(field_39, 0, 9);
        memset(field_42, 0, 9);
        SetFlag400(0);
    }
    CfPartsElem4C& operator=(const CfPartsElem4C& other) {
        memcpy(this, &other, sizeof(CfPartsElem4C));
        return *this;
    }
    void set(const ml::CVec3& pos, f32 radius, u8 spawnFlags, u16 flags) {
        mPos = pos;
        mRadius = radius;
        mFlags24 = spawnFlags;
        field_20 = flags;
        field_18 = 0.0f;
    }
    bool isFlag(u32 mask) const { return (field_1E & mask) != 0; }
    void SetFlag400(int enable) {
        if (enable) {
            field_1E |= 0x400;
        } else {
            field_1E &= ~0x400;
        }
    }
    // Members of the group (1-8) still owed to the field.
    u8 getPending(u32 group) const { return field_39[group]; }
    bool TestFlag400() { return (field_1E & 0x400) != 0; }
    bool TestFlag8() { return (field_1E & 0x8) != 0; }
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

// One live enemy party (0xA4): up to 16 member object ids plus its serial
// (+0x94) and state words. Named by the retail RTTI string of the manager's
// list, "reslist<cf::CfPartyInfo *>", which holds pointers to these slots.
struct CfPartyInfo {
    u32 GetField94() { return mField94; }
    u16 GetField9E();
    void SetField8C(float val) { mField8C = val; }
    CfObjectActor* ResolveLinkedObj();
    CfObjectActor* GetEnemySlotAt(u32 idx);
    u32 GetSlotEntryAt(unsigned long idx);  // object id of slot idx
    int FindVoiceIndex(u32 key);
    int RegisterEntry(CfObjectEne* obj, u32 row, u32 flags);
    int UnregisterEntry(CfObjectActor* obj);
    int HasAnyEntry();
    void ResolveSlotReplayIds();
    void releaseMembers(); // name-guess
    void Init();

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
    CfPartsElem4C* findElem(u16 key);
    void LoadBdatTables();
    void CheckPlayerReload(const ml::CVec3* pos, f32 radius);
    int FindActorForFileEvent();
    void UpdateElemSpeeds();
    void UpdatePartyState(f32 radius);
    void RebuildPartyTable(f32 radius);
    void releaseEmptyParties(); // name-guess
    CfPartsElem4C* FindEntryById(u32 id);
    void ResolveActorEntry(u32 id);
    CfPartyInfo* FindActorById(u32 id);
    CfObjectActor* FindActorByObj(CfObjectEne* obj);
    CfPartsElem4C* FindPartsElem(CfObjectActor* obj);
    void InitChangeRecord(u32 id);
    CfObjectEne* SpawnEnemy(u16 id, u16 row, u16 group, CfPartsElem4C* elem);
    void RemoveBattleEntry(CfObjectActor* obj);
    void ReleaseEntryWithDrop(CfObjectActor* obj, int silent, int dropEnabled);

    /* 0x0000 */ fixvector<CfPartsElem4C, 0x200> mElems;
    /* 0x9804 */ fixvector<CfPartyInfoSortKey, 0x200> mNear;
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

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
void CPartsChange_SetLoadFlag(int arg);
