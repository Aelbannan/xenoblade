#pragma once

#include "kyoshin/CSystemWindowApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectPoint.hpp"
#include "kyoshin/cf/object/IObjectInfo.hpp"
#include "kyoshin/cf/object/CActorParam.hpp"

// Forward declarations for the C-linkage imports below.
class UnkClass_805764CC;
namespace cf { class CfObjectMove; class CActParamAnimGame; }

// Named marker object of a gimmick; it exists while the player is near.
struct CfGimmickReg {
    cf::CfObjectPoint* mObject;

    void UnregisterSpawnedObject();
    void UpdateProximity(const ml::CVec3* point, s32 index, f32 radius, s32 mod, s32 arg7);
};

namespace cf {

class CfGameManager;

// Area collider block (0x48): placement matrix built and inverted by
// CfGimmick_BuildColliderMtx, the bdat area extents, and the placement kind
// that selects the overlap checker (gGimmickCheckers).  The extents are
// an array: MWCC copies a float array word-wise in a struct copy, while the
// scalar distance moves through lfs/stfs (retail CfGimmickJump_RefreshMatrices).
struct CfGimmickCollider {
    /* 0x00 */ ml::CMat34 matrix;  // 3x4 placement matrix (inverted)
    /* 0x30 */ f32 extents[4];  // radius / half-width, vertical high, vertical low, depth
    /* 0x40 */ f32 distance;    // squared interaction distance
    /* 0x44 */ u32 kind;        // placement kind (0..4)

    void BuildColliderMtx(const f32* basis, const ml::CVec3* point);
};

class CfGimmick : public IObjectInfo {
public:
    // One per derived class.
    enum GimmickType {
        GIMMICK_OBJECT = 1,
        GIMMICK_LOCK = 2,
        GIMMICK_ELV = 3,
        GIMMICK_WARP = 4,
        GIMMICK_JUMP = 5,
        GIMMICK_ITEM = 6,
        GIMMICK_ENE = 7,
        GIMMICK_SAVE_OFF = 8,
    };

    CfGimmick();
    virtual ~CfGimmick();                                        // +0x08
    virtual void releaseEffect(CfObjectEff* eff);                // +0x0C
    virtual void CfGimmick_Update();                             // +0x10 (per-frame update; base no-op)
    virtual void scriptStart();                                  // +0x14, script setGimmick(id, 0)
    virtual void scriptStop();                                   // +0x18, script setGimmick(id, 1)
    virtual void scriptFinish();                                 // +0x1C, script setGimmick(id, 2)
    virtual void CfGimmick_UpdateColliderMatrix();               // +0x20

    // vptr at 0x00 (compiler-managed)
    /* 0x04 */ ml::CVec3 mPos;  // bdat area position (CfGimmick_LoadBdatAreaPos)
    /* 0x10 */ ml::CVec3 mRot;  // bdat area rotation (CfGimmick_LoadBdatAreaRotation)
    /* 0x1C */ CfGimmickCollider mCollider;  // area collider (CfGimmick_BuildColliderMtx)
    /* 0x64 */ u16 mRowId;       // row in the bdat table; also the gimmick's save flag (FLAG_GIMMICK + id)
    /* 0x66 */ u16 mRectype;     // rectype: trigger bits of CfGimmick_QueryTrigger; 0x8000 is set by the code
    /* 0x68 */ u16 mMapObjId;    // mapOBJ
    /* 0x6A */ u16 mMsgId;       // MSGID
    /* 0x6C */ u16 mStoryMin;    // S_FLG_MIN: story progress from which the gimmick works
    /* 0x6E */ u16 mStoryMax;    // S_FLG_MAX: and up to which it does
    /* 0x70 */ u8 mLod[4];       // LOD model ids (meaning per gimmick type)
    /* 0x74 */ u32 mStateFlags;  // meaning per gimmick type
    /* 0x78 */ CfObjectEff* mEffectObj;  // name-guess: running effect; its mListener points back here
    /* 0x7C */ CfGimmickReg mMarker;     // name-guess
    /* 0x80 */ u16 mSoundHandle;
    /* 0x82 */ u16 mGimmickType;  // GimmickType

    // True when the player has touched the marker `obj`. name-guess
    int isTouched(const CfObjectPoint* obj);
    void StopManagedSound();
    // Bdat area loaders: read this gimmick's row (mRowId) from the file
    // data in *holder. The second argument is the CBdat::getInstance()
    // singleton, passed through but unused.
    void LoadBdatAreaPos(f32* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatAreaExtents(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatClAreaExtents(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder);
    void LoadBdatAreaRotation(f32* out, CBdat* bdat, BdatHeader** holder);
    // Indexed variants: stamp the area letter ('A' + index) into the shared
    // column names first.
    void LoadBdatAreaPosIndexed(f32* out, CBdat* bdat, BdatHeader** holder, int index);
    void LoadBdatAreaExtentsIndexed(CfGimmickCollider* out, CBdat* bdat, BdatHeader** holder, int index);
    void LoadBdatAreaRotationIndexed(f32* out, CBdat* bdat, BdatHeader** holder, int index);
    void releaseEffectObj(); // name-guess
    void PushRefreshValue(float value);

    // Make the map use the weather of `area` instead of its own while `enable` is set. name-guess
    void setWeatherArea(int enable, u32 area);

    bool testFlag(u32 mask) const { return (mStateFlags & mask) != 0; }
};

} // namespace cf

#include "kyoshin/code_801F3BE0.hpp"  // CGimmickGlobal, getGimmickGlobal (owner)
#include "kyoshin/cf/CfSoundMan.hpp"


// u32-view of the 12-byte position block: CfGimmick_UpdatePartyState copies the player
// target vector with integer lwz/stw moves (no float conversion).
struct CfGimmickVec3u {
    u32 x;  // 0x00
    u32 y;  // 0x04
    u32 z;  // 0x08
};


// Player object helpers are provided by cf::CfObject / cf::CfObjectMove
// (vtable slots +0x74, +0xAC, +0xCC, +0x160 and raw field +0xC4).

// ---------------------------------------------------------------------------
// C-linkage imports (retail symbol names - keep linkage/signatures verbatim)
// Relocated from CfGimmick.cpp; do NOT "fix" the mangled names.
// ---------------------------------------------------------------------------

// Cross-TU callees (resolved via the retail symbol map).
class UnkClass_805764CC;
#include "kyoshin/cf/CtrlRemoteApi.hpp"
#include "kyoshin/ObjListAccess.hpp"

// Small-data globals accessed by CfGimmick-region helpers (@sda21 loads/stores).
// Marker object the player has touched this frame.
extern const cf::CfObjectPoint* gGimmickTouchedObject;
// Set every frame by CfGimmick_UpdatePartyState: 0x1 not in battle, 0x2 player ready, 0x4 event, 0x8 screen faded,
// 0x20 / 0x40 party member 1 / 2 does not count for triggers.
extern u32 gGimmickPartyFlags;
// First row of the object gimmick table minus 1; written only. name-guess
extern u32 gGimmickRowOffset;
extern float gGimmickMoveRateScale;
// Handle of the ambient sound that belongs to a gimmick's weather area.
extern u16 gGimmickEnvSound;
// LOD models the player collides with (all but the lifts); swapped into the collision query. name-guess
extern int gGimmickLodSeenBits[10];

// Position of the leading player.
extern ml::CVec3 gGimmickPlayerPos;

// How far the screen is faded in (1 minus the alpha of the fade colour).
extern f32 gGimmickFadeRate;


// Bdat table data used by CfGimmick_LookupBdatGimmickName / CfGimmick_LoadBdatAreaPos columns.
extern const char* gGimmickBdatColumns[];
// Returned when CfGimmick_LookupBdatGimmickName cannot fetch a column row.
extern const void* gGimmickFallbackName[2];

// Column-capacity helpers (CBdat row begin/count).

// Player per-heal helpers paired with setTransparency (+0x168).

// CfSoundMan_PlayLinkedParam(u32 mode, u32 value, u32 playerValue, float first, float second)
// u32 spellings (not unsigned int): must match CfObjectImplMove.hpp/UnityHelpers exactly
void CfGimmick_SetFlag(u32 id, u32 value);
// Checker functions dispatched by the collider's placement kind (gGimmickCheckers).
typedef int (*CfGimmickChecker)(cf::CfGimmickCollider*, const ml::CVec3*, const ml::CVec3*);
extern CfGimmickChecker gGimmickCheckers[];
// Facing of the leading player.
extern f32 gGimmickPlayerRotY;

void ObjPoint_SetName_13FC(cf::CfObjectPoint* ths, const char* name, int val);

// Message-posting helpers (CUICfManager.cpp / CUIWindowManager.cpp).
// Shared message format buffer (retail .data, absolute-address access).
extern char gGimmickMessageBuffer[128];
// CfGimmick-region helpers (bodies in CfGimmick.cpp).
unsigned int CfGimmick_IsMessageSystemBusy();
int CfGimmick_PostGimmickName(int index);
int CfGimmick_QueryTrigger(u32 mask, cf::CfGimmickCollider* gimmick, const ml::CVec3* point, const f32* ang, const cf::CfObjectPoint* obj);
int CfGimmick_CheckerKind0Always(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
int CfGimmick_CheckerCylinderXZ(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
int CfGimmick_CheckerCylinderLocal(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
int CfGimmick_CheckerBoxExtent(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
int CfGimmick_CheckerBoxLocal(cf::CfGimmickCollider* collider, const ml::CVec3* point, const ml::CVec3* center);
int CfGimmick_CheckTriggerGated(u32 mask, cf::CfGimmickCollider* gimmick, const ml::CVec3* point, const f32* ang, const cf::CfObjectPoint* obj);
// Fade the three players out or in over `frames`; 0 at once. name-guess
void CfGimmick_FadeOutParty(float frames);
void CfGimmick_FadeInParty(float frames);
void CfGimmick_UpdatePartyState(const cf::CfObjectPoint* touched, s32 skipPc1, s32 skipPc2);
// Whether every enemy of the group is dead (or absent). name-guess, as is CfGimmick_UpdatePartyState.
int CfGimmick_IsEneGroupDead(u32 groupId);
cf::CfObjectPoint* CfGimmick_SpawnNamedObject(const char* name, int other, const ml::CVec3* point);
const char* CfGimmick_LookupBdatGimmickName(int index, int mod);
int CfGimmick_IsFlagSet(u16 flag);
int CfGimmick_IsNamedDefeated(u16 flag);
u32 CfGimmick_PlaySoundAtPos(u16 id, const ml::CVec3* pos);
u32 CfGimmick_PlaySoundAtPosScaled(u16 id, const ml::CVec3* pos, f32 distance);
