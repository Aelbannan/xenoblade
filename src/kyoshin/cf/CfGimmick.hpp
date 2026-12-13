#pragma once

#include "kyoshin/CSystemWindowApi.hpp"
#include <types.h>
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

// Forward declarations for the C-linkage imports below.
class UnkClass_805764CC;
struct BdatFileData;
namespace cf { class CfObjectMove; }

// Container whose first member (0x00) is a registered-object pointer used by
// CfGimmick_UnregisterSpawnedObject to unregister from the global resource manager.
struct CfGimmickObject;  // defined below
struct CfGimmickReg {
    CfGimmickObject* field_00;

    void UnregisterSpawnedObject();
    void UpdateProximity(const ml::CVec3* point, s32 index, f32 radius, s32 mod, s32 arg7);
};

namespace cf {

class CfGameManager;

// Area collider block (0x48): placement matrix built and inverted by
// CfGimmick_BuildColliderMtx, the bdat area extents, and the placement kind
// that selects the overlap checker (jumptable_eu_80535830).  The extents are
// an array: MWCC copies a float array word-wise in a struct copy, while the
// scalar distance moves through lfs/stfs (retail CfGimmickJump_RefreshMatrices).
struct CfGimmickCollider {
    /* 0x00 */ f32 matrix[12];  // 3x4 placement matrix (inverted)
    /* 0x30 */ f32 extents[4];  // radius / half-width, vertical high, vertical low, depth
    /* 0x40 */ f32 distance;    // squared interaction distance
    /* 0x44 */ u32 kind;        // placement kind (0..4)

    void BuildColliderMtx(const f32* basis, const ml::CVec3* point);
};

class CfGimmick : public IObjectInfo {
public:
    CfGimmick();
    virtual ~CfGimmick();                                        // +0x08
    virtual void releaseEffect(CfObjectEff* eff);                // +0x0C
    virtual void CfGimmick_Update();                             // +0x10 (per-frame update; base no-op)
    virtual void setBusyBit();                                     // +0x14
    virtual void clearStepBits();                                     // +0x18
    virtual void finishStep();                                     // +0x1C
    virtual void CfGimmick_UpdateColliderMatrix();               // +0x20

    // vptr at 0x00 (compiler-managed)
    /* 0x04 */ ml::CVec3 field_04;  // bdat area position (CfGimmick_LoadBdatAreaPos)
    /* 0x10 */ ml::CVec3 field_10;  // bdat area rotation (CfGimmick_LoadBdatAreaRotation)
    /* 0x1C */ CfGimmickCollider mCollider;  // area collider (CfGimmick_BuildColliderMtx)
    /* 0x64 */ u16 field_64;
    /* 0x66 */ u16 field_66;
    /* 0x68 */ u16 field_68;
    /* 0x6A */ u16 field_6A;
    /* 0x6C */ u16 field_6C;
    /* 0x6E */ u16 field_6E;
    /* 0x70 */ u8 mLod[4];  // LOD model ids (meaning per gimmick type)
    /* 0x74 */ u32 field_74;
    /* 0x78 */ CfObjectEff* field_78;  // bound effect object (back-pointer at its +0xB0)
    /* 0x7C */ CfGimmickReg field_7C;  // spawned gimmick-object registration slot
    /* 0x80 */ u16 field_80;
    /* 0x82 */ u16 field_82;   // gimmick type id (set by the derived ctors)

    int CfGimmick_CheckerKind0Always();
    void StopManagedSound();
    // Bdat area loaders: read this gimmick's row (field_64) from the file
    // data in *holder. The second argument is the Bdat_GetTable_AA34()
    // singleton, passed through but unused.
    void LoadBdatAreaPos(f32* out, void* bdat, BdatFileData** holder);
    void LoadBdatAreaExtents(CfGimmickCollider* out, void* bdat, BdatFileData** holder);
    void LoadBdatClAreaExtents(CfGimmickCollider* out, void* bdat, BdatFileData** holder);
    void LoadBdatAreaRotation(f32* out, void* bdat, BdatFileData** holder);
    // Indexed variants: stamp the area letter ('A' + index) into the shared
    // column names first.
    void LoadBdatAreaPosIndexed(f32* out, void* bdat, BdatFileData** holder, int index);
    void LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, void* bdat, BdatFileData** holder, int index);
    void LoadBdatAreaRotationIndexed(f32* out, void* bdat, BdatFileData** holder, int index);
    // Detach and release the bound effect object (field_78).
    void clearManagerBinding();
    void PushRefreshValue(float value);

    // Set or clear global gimmick flag 0x80 and record the value.
    void setGlobalFlag80AndValue(int flag, u32 value);

    bool testFlag(u32 mask) const { return (field_74 & mask) != 0; }
};

} // namespace cf

#include "kyoshin/code_801F3BE0.hpp"  // CGimmickGlobal, getUnk80664658 (owner)
#include "kyoshin/cf/CfSoundMan.hpp"


// u32-view of the 12-byte position block: CfGimmick_UpdatePartyAnchorState copies the player
// target vector with integer lwz/stw moves (no float conversion).
struct CfGimmickVec3u {
    u32 x;  // 0x00
    u32 y;  // 0x04
    u32 z;  // 0x08
};


// Object spawned by CfGimmick_UpdateProximity via spawnMaskedObject.  The vtable is used to
// invoke slots 0x158 (activate) and 0x9C (set position); field_90 is the
// spawned/active flag.
struct CfGimmickObject : public cf::CfObject {
    // CfObject base at 0x00 (vtable + fields to 0x90); tail holds gimmick flag
    u8 field_90;                // 0x90
    int CfObject_initialize(cf::CfObjectImpl* impl) override { return 1; }
    void CfObject_UnkVirtualFunc4() override {}
    void CfObject_UnkVirtualFunc7() override {}
    void CfObject_setImpl(cf::CfObjectImpl* impl) override {}
    void CfObject_setMoveTargetVec(const ml::CVec3* vec) override { (void)vec; }
    // Slot 0x158 (base setPointEnabled): records the spawned/active flag.
    void setPointEnabled(int flag) override { field_90 = (u8)flag; }
    void setPos(const ml::CVec3* pos) { CfObject_setMoveTargetVec(pos); }
    // Retail CfGimmick_SpawnNamedObject/8020A6B0 reach slot 0x158 through a virtual
    // dispatch (lwz 0x158 + bctrl); spelling that here as setPointEnabled()
    // grows this TU by +0x14 per spawner and blows the +0x24 split budget,
    // so activate keeps the baseline direct store (same bytes as before)
    // while the real override above fills the vtable slot. The missing
    // virtual dispatch in the two spawners is a recorded non-pad residual.
    void activate(int flag) { field_90 = (u8)flag; }
};

// Player object helpers are provided by cf::CfObject / cf::CfObjectMove
// (vtable slots +0x74, +0xAC, +0xCC, +0x160 and raw field +0xC4).

// Circular object list returned by getReslistB48 / getReslistB68.  The head
// node stored at +0x04 is the sentinel; real nodes are reached from head->next
// and terminate when they wrap back to head.
struct CfGimmickListNode {
    CfGimmickListNode* next;    // 0x00
    u8 gap04[0x08 - 0x04];      // 0x04..0x07
    cf::CfObject* object;       // 0x08
};
struct CfGimmickList {
    u32* field_00;              // 0x00
    CfGimmickListNode* head;    // 0x04
};

// Player sub-object (base at getPlayer(i)-0x3E9C) used for the per-player
// eligibility checks in CfGimmick_QueryTrigger.
struct CfPlayerSub3F60 {
    u8 pad[0x4EC];
    u32 field_4EC;              // 0x4EC
    bool isFlag(u32 mask) const { return (field_4EC & mask) != 0; }
};
struct CfPlayerSpot {
    void** vtable;              // 0x00 (object at player+0x3E9C; slot 0xAC yields the target)
};
// Leading part of the player actor that precedes its +0x3E9C object sub-object:
// the actor's CActorParam base (HP query at vtable +0x128).
struct CfPlayerHead : cf::CActorParam {
    u8 pad[0x3E9C - sizeof(cf::CActorParam)];
};
// Player base object scanned by CfGimmick_CheckFightListPlayerAlive.  HP is CActorParam::CActorParam_getHp at +0x128.
// The fight-list / getPlayer object is its CfPlayerSpot base at +0x3E9C, so
// static_cast between the two applies the null-checked 0x3E9C adjust.
struct CfPlayerBase : CfPlayerHead, CfPlayerSpot {
    u8 pad2[0x3F04 - 0x3EA0];
    u32 field_3F04;             // 0x3F04 - state bits (0x40 raised by GimObjDriveSpawnEffects)
    u32 field_3F08;             // 0x3F08 - state bits (0x08000000 raised by GimObjDriveSpawnEffects)
    u8 pad3[0x3F60 - 0x3F0C];
    void* subField3F60;         // 0x3F60
    u8 pad4[0x456C - 0x3F64];
    u16 id456C;                 // 0x456C - party id (high 12 bits) / slot (low nibble)
};

// CfGimmick::field_78 dispatch at +0x88 is driven through the CfObject view
// (CfObject_pushRefreshValue slot, float arity) at the CfGimmick_PushRefreshValue
// definition in CfGimmick.cpp.

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Relocated from CfGimmick.cpp; do NOT "fix" the mangled names.
// ---------------------------------------------------------------------------

// Cross-TU callees (resolved via the retail symbol map).
class UnkClass_805764CC;
void removeManagedObject(UnkClass_805764CC* self, void* target);
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// Small-data globals accessed by CfGimmick-region helpers (@sda21 loads/stores).
extern "C" u32 gGimmickPartyId;
// Story-flag probes: test flag `flag` in the 0x2CC8 / 0x1D44 flag banks.
extern "C" int CfGimmick_CheckStateFlag2CC8(u16 flag);
extern "C" int CfGimmick_CheckStateFlag1D44(u16 flag);
extern "C" u32 gGimmickPartyFlags;
// Cached value written by CfGimmick_SetGlobalB8Value (retail: single stw + blr).
extern "C" u32 gGimmickSelectedRow;
extern "C" float gGimmickMoveRateScale;
extern "C" u16 gGimmickInitFlags;
extern "C" int gGimmickPartySlotState[10];

// Reference point the gimmick range checks are measured from.
extern "C" ml::CVec3 gGimmickAnchorPoint;

// Downward drop offset recorded by CfGimmick_UpdatePartyAnchorState when the stage ground is
// above zero (.sdata).
extern "C" f32 gGimmickDropOffset;


// Bdat table data used by CfGimmick_LookupBdatGimmickName / CfGimmick_LoadBdatAreaPos columns.
extern "C" const void* gGimmickBdatColumns[];
// Returned when CfGimmick_LookupBdatGimmickName cannot fetch a column row.
extern "C" const void* gGimmickFallbackName[2];

// Column-capacity helpers (CBdat row begin/count).
extern "C" void* Bdat_GetTable_AA34();
u32 Bdat_GetRowBase_B41C(void* bdat);
extern "C" u32 Bdat_GetMaxRow_B1EC(void* bdat);

// Player per-heal helpers paired with CfObject_syncModelRate (+0x168).
extern "C" void CfObjectMove_setMoveSpeedGated(cf::CfObjectMove* player, float value);
extern "C" void CfObjectMove_setMoveSpeed(cf::CfObjectMove* player, float value);

// CfSoundMan_PlayLinkedParam(u32 mode, u32 value, u32 playerValue, float first, float second)
// u32 spellings (not unsigned int): must match CfObjectImplMove.hpp/UnityHelpers exactly
void CfGimmick_TriggerSound2CC8(u32 id, u32 value);
// Play a positional gimmick sound (falloff 30 / `distance`); returns the
// sound handle.
extern "C" u32 CfGimmick_PlaySoundAtPos(u16 id, const ml::CVec3* pos);
extern "C" u32 CfGimmick_PlaySoundAtPosScaled(u16 id, const ml::CVec3* pos, f32 distance);

// Checker functions dispatched by the collider's placement kind (jumptable_eu_80535830).
typedef int (*CfGimmickChecker)(cf::CfGimmickCollider*, const ml::CVec3*, const ml::CVec3*);
extern "C" CfGimmickChecker jumptable_eu_80535830[];
CfGimmickList* getReslistB48();
CfGimmickList* getReslistB68();
// Fixed rotation angle used by CfGimmick_QueryTrigger's mask-0x4 occlusion test.
extern "C" f32 gGimmickFixedRotationAngle;

extern "C" void ObjPoint_SetName_13FC(void* obj, const char* name, int arg);
// Create/attach a gimmick object (C-ABI, unmangled): manager first, then flags.
extern "C" CfGimmickObject* spawnMaskedObject(void* mgr, int a, int b, int c);

// Message-posting helpers (CUICfManager.cpp / CUIWindowManager.cpp).
u32 UIWin_GetInstance();
// Shared message format buffer (retail .data, absolute-address access).
extern "C" char gGimmickMessageBuffer[128];
