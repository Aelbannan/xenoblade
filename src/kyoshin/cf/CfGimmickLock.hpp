#pragma once

#include <types.h>
#include "kyoshin/cf/CfGimmick.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"  // real type for field_78 battle actors
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)

namespace cf {

// Region/collision sub-object embedded in CfGimmickLock at 0x8C and 0x140.
// Its methods live in the 0x804B0xxx library (not decompiled in this repo);
// the lock only reads/writes the state word and timer below.
struct CfGimmickLockSub {
    u8 pad_00[0xAC];   // 0x00..0xAB
    u32 state;         // 0xAC
    u8 pad_B0[2];      // 0xB0..0xB1
    u16 timer;         // 0xB2
};

// Player object base (list-object pointer minus 0x3E9C) read by CfGimmickLock_MarkSlots.
struct CfGimmickLockPlayer {
    u8 pad_00[0x63C];
    f32 field_63C;              // 0x63C - read by CfGimmickLock_Update (distance addend)
    u8 pad_640[0x3374 - 0x640];
    u32 flags3374;              // 0x3374 - per-player "locked" bit word
    u8 pad_3378[0x456C - 0x3378];
    u16 id456C;                 // 0x456C - lock id (>> 4 compared to lockId[])
};

// Lock gimmick (size 0x1FC).  Base fields used: field_04 (area position),
// field_10 (area rotation), field_1C (collider view; its extents are
// field_4C..field_58), field_60 (placement kind / state index), field_64
// (bdat row), field_66 (config flags), field_6A (resource id), field_6C /
// field_6E (unlock bounds), field_74 (state flags), field_78 (spawned battle
// actor), field_82 (gimmick type id = 2).
class CfGimmickLock : public CfGimmick {
public:
    CfGimmickLock(int row);
    virtual ~CfGimmickLock();
    virtual void CfGimmick_Update();                // +0x10
    virtual void CfGimmick_UpdateColliderMatrix();  // +0x20 (geometry rebuild)

    // Spawned battle actor (base field_78 is the shared manager-object slot).
    cf::CfObjectMove* actor() const { return (cf::CfObjectMove*)field_78; }

    /* 0x84 */ u16 lockId[4];
    /* 0x8C */ CfGimmickLockSub subA;
    /* 0x140 */ CfGimmickLockSub subB;
    /* 0x1F4 */ f32 field_1F4;
    /* 0x1F8 */ s16 field_1F8;   // unlock timer (signed - read with lha in CfGimmick_Update)
};

// Function-pointer types for the vtable slots the lock invokes on the
// game-manager object stored in field_78 (see CfGimmickLock_Activate).
typedef void (*CfGimmickLockSetPosFn)(void*, const f32*);
typedef void (*CfGimmickLockSetYFn)(void*, f32);
typedef void (*CfGimmickLockSetScaleFn)(void*, f32);
typedef void* (*CfGimmickLockGetTargetFn)(void*);

} // namespace cf

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names verbatim).  Wrapped in extern "C" so
// MWCC emits unmangled reloc names (repo norm, cf. CfGimmickElv.hpp).
// ---------------------------------------------------------------------------

// CfGimmick TU helpers (defined in CfGimmick.cpp).
extern "C" void CfGimmick_ClearManagerBinding(cf::CfGimmick* self);
extern "C" void CfGimmick_BuildColliderMtx(void* matrix, const f32* basis, const ml::CVec3* point);
extern "C" void CfGimmick_LoadBdatAreaPos(cf::CfGimmick* self, float* out, void* unused, void* holder);
extern "C" void CfGimmick_LoadBdatAreaExtents(cf::CfGimmick* self, cf::CfGimmick* out, void* unused, void* holder);
extern "C" void CfGimmick_LoadBdatAreaRotation(cf::CfGimmick* self, f32* out, void* bdat, void* table);

// 0x804B0xxx region-object library (not decompiled here).
extern "C" void ColiNodeInit(void* region);
extern "C" void ColiListAppend(void* manager, void* region);
extern "C" void Coli_ListRemoveNode(void* manager, void* region);
extern "C" int ColiCheckMoveRadius(void* region, void* target, int arg2, int arg3, f32 dist);
extern "C" void __dt__804B095C(void* self, int flag);
extern "C" void ColiSetMoveVecFlagged(void* region, const f32* vec);
extern "C" void ColiSetMoveVec2(void* region, int flag, f32 a, f32 b);
extern "C" void ColiSetAxisBlockInverse(void* region, const f32* vec);
extern "C" void ColiSetAxisBlockRotInverse(void* region, const f32* vec, const ml::CVec3* rot);

// CfGameManager object factory / player accessors.
extern "C" void* createBattleActor__Q22cf13CfGameManagerFv(u32 value, u32 unused);
// cf::CfGameManager::getPlayer(int) is declared in "kyoshin/cf/CfGameManager.hpp".

// CfGimmick-TU helpers (CfGimmick.cpp).
extern "C" int CfGimmick_CheckFightListPlayerAlive();
extern "C" void CfGimmick_PostGimmickName(u16 resourceId);
extern "C" unsigned int CfGimmick_IsMessageSystemBusy();
void CfGimmick_SetGlobalFlag8008();

// Scene / frame-time helpers.
extern "C" void* Scn_HasCamItem(void* a, void* b);
extern "C" void setChild34Sc_(void* obj, const void* src);
extern "C" void CtrlMoveEne_MarkActiveSteady(u8* target);

// Same-TU functions (C-linkage names, defined in CfGimmickLock.cpp).
void CfGimmickLock_Refresh(cf::CfGimmickLock* self);
void CfGimmickLock_Activate(cf::CfGimmickLock* self);
void CfGimmickLock_MarkSlots(cf::CfGimmickLock* self, int flag);

// Small-data constants / globals.
#include "kyoshin/cf/CfObjectEnumList.hpp"  // owning header for sEneColiProbe
#include "kyoshin/cf/CfBdat.hpp"  // cf::CfBdat::spCurFieldLockFileData
extern const void* sGimmickLockIdColumns[2];      // sda21 pointer table (first word is lock-id column name buffer)
extern void* gmCurrentView;    // scene/manager global
extern u32 gGimmickPartyFlags;

// Free functions defined in this TU (real C++ linkage, retail-mangled names).
void gimmickLockClearBinding(cf::CfGimmickLock* self);
int gimmickLockDispatchState(cf::CfGimmickLock* self, void* target);
