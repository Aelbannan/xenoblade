#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include <types.h>
#include <revolution/MTX.h>  // nw4r::math::VEC3 (segment-projection helper decl)
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CtrlNpcApi.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include "kyoshin/cf/CtrlMoveNpc.hpp"

namespace cf { class CActParamAnimGame; }

namespace cf {

// Word-triple input for CtrlNpcStoreTargetActivate (raw word copy into mTargetPosX..mTargetPosZ);
// also the return shape of CCtrlNpcChar's position getter at vtable +0xac.
struct CtrlNpcVec3W {
    u32 x;   // 0x00
    u32 y;   // 0x04
    u32 z;   // 0x08
};

// Character-model object reached through CtrlNpc::field_28 (CfObjectMove
// family, cf-chain vtable). Real virtuals are on CfObject/CfObjectModel/
// CfObjectMove/CObjectState/CObjectParam - this struct is now a plain data
// view with no vtable; virtual calls go via the owning class.
struct CCtrlNpcChar {
    void* _vptr;                 // 0x00 vtable (retail CfObject vtable)
    u32 field_04;
    u8 _pad08[0x68 - 0x08];       // 0x08..0x67
    u32 mFlags68;                 // 0x68 flags word (bits 0x00100000 / 0x2000 tested; CfObject::mFlags68)
    u8 _pad6C[0x74 - 0x6C];       // 0x6C..0x73
    u8* mTalkWindow;              // 0x74 name-guess: talk-window/text object passed as self to UIWin_CreateTalkWin/UIWin_ShowTalkWindow
    u8 _pad78[0x8C - 0x78];       // 0x78..0x8B
    u16 mNpcKind;                 // 0x8C name-guess: NPC-kind row index in FLD_npclist (bdat row selector; values 0x91/0x2FA gate special moves)
    u8 _pad8E[0x98 - 0x8E];       // 0x8E..0x97
    CScnItemModel* mSubObj98;     // 0x98 character model (CfObjectModel::mSubObj98; vfunc44 node lookup, flags7A4)
    u8 _pad9C[0xC4 - 0x9C];       // 0x9C..0xC3
    cf::CActParamAnimGame* mTarget0; // 0xC4 primary anim target (CfObjectMove::mTarget[0])
    u8 _padC8[0x6C4 - 0xC8];      // 0xC8..0x6C3
    u32 mAnimState;               // 0x6C4 name-guess: armed anim/action id (1 = reset by resetAnimModeArgs; 0x21..0x2A = active states)
};
// View of CfObject at field_28 for field access (overlay, not inheritance)
inline CCtrlNpcChar* NpcCharView(CfObjectMove* obj) { return reinterpret_cast<CCtrlNpcChar*>(obj); }

// NPC controller: drives a talkable NPC's action/talk state through the
// embedded NPC move controller (CtrlMoveNpc at +0x30). Size 0x180.
class CtrlNpc : public CtrlBase {
public:
    CtrlNpc(void* owner);
    virtual ~CtrlNpc();
    virtual void updateInput();         // 0x0C
    virtual int vfunc10();              // 0x10
    virtual void updateAction();        // 0x58
    virtual void updateTalk();          // 0x5C

    CtrlMoveNpc mMove;             // 0x30..0xAB NPC move controller
    // Raw-word / float views of the movement-target words (ctor stores floats,
    // func_80094E44 / CtrlNpcArmMoveTarget5 copy the position getter's raw words).
    union { f32 f; u32 u; } mSavedPosX;  // 0xAC name-guess: saved character-position word (x)
    union { f32 f; u32 u; } mSavedPosY;  // 0xB0 name-guess: saved character-position word (y)
    union { f32 f; u32 u; } mSavedPosZ;  // 0xB4 name-guess: saved character-position word (z)
    s16 mWaitTimer;                // 0xB8 name-guess: random 64..191-frame countdown armed in CtrlNpcTurnToTarget, ticked in CtrlNpcUpdateMovement
    s16 mTurnTimer;                // 0xBA name-guess: countdown ticked by CtrlNpcTickTimer (expiry sets busy state 1); reloaded from field_DE when mWaitTimer expires
    s16 mWanderTimer;              // 0xBC name-guess: wander timer (creep/wait counter in CtrlNpcAdvanceWaypoint)
    s16 mBusyState;                // 0xBE busy/action step state (indexes the per-action handler tables; advanced by the step handlers)
    u16 field_C0;                  // 0xC0
    u8 mCarryArmFlag;              // 0xC2 name-guess: set by CtrlNpcSetFlagActivate; latched into mCarryFlag on the next CtrlNpcRestartMoveTimer
    u8 mCarryFlag;                 // 0xC3 name-guess: forces the game-clock carry on the next CtrlNpcRestartMoveTimer
    u16 mWaypointIdx;              // 0xC4 current waypoint index into mTargets
    union {
        u16 mActWord;              // 0xC6 name-guess: packed pending-action word (see mActC6)
        struct {
            u16 mAction : 8;       // high byte: pending action id
            u16 mPending : 8;      // low byte: pending-move flag
        } mActC6;
    };
    u32 mTargetPosX;               // 0xC8 name-guess: approach-target position word (x)
    u32 mTargetPosY;               // 0xCC name-guess: approach-target position word (y)
    u32 mTargetPosZ;               // 0xD0 name-guess: approach-target position word (z)
    f32 field_D4;                  // 0xD4
    f32 mMoveFactor;               // 0xD8 name-guess: movement progress/speed factor fed to the character (CfObject_getMoveFactor mirror)
    u16 mArrivedFlag;              // 0xDC name-guess: set in CtrlNpcSetAction when within range of the saved position; forces clock carry in CtrlNpcRestartMoveTimer
    s16 field_DE;                  // 0xDE
    // Movement target array at 0xE0..0xF7 (8 x 12-byte vec-word triples).
    // Written as raw words by some helpers, copied element-wise by
    // CtrlNpcInitMoveWindow; readers needing floats reinterpret_cast to ml::CVec3.
    struct NpcTargetPos {
        u32 x;
        u32 y;
        u32 z;
    };
    union {
        NpcTargetPos mTargets[8];      // 0xE0..0xF7 movement targets
        u32 mTargetsW[24];             // raw-word view
    };
    u8 _padF8[0x158 - 0x140];      // 0x140..0x157
    f32 mEndHeading;               // 0x158 name-guess: final heading in degrees (360 = unspecified sentinel)
    u16 mTargetCount;              // 0x15C name-guess: waypoint count in mTargets
    u8 _pad15E[0x160 - 0x15E];     // 0x15E..0x15F
    u32 mWindowBegin;              // 0x160 name-guess: event-window begin (game-clock seconds)
    u32 mWindowEnd;                // 0x164 name-guess: event-window end (game-clock seconds)
    u16 mWindowFrames;             // 0x168 event-window length (frames)
    u16 mElapsedFrames;            // 0x16A elapsed movement time (frames*60 scale)
    s16 mAnimMain;                 // 0x16C name-guess: primary anim id (CtrlNpcArmMoveTarget5 animMain)
    s16 mAnimAlt1;                 // 0x16E name-guess: alternate anim id 1 (animAlt1)
    s16 mAnimAlt2;                 // 0x170 name-guess: alternate anim id 2 (animAlt2)
    u16 mHeadingTrackFlag;         // 0x172 name-guess: talk-heading tracking active (saved heading not yet reached)
    u16 mSavedAnimPage;            // 0x174 name-guess: saved talk anim page id fed back via setAnimModeArgs
    u8 _pad176[0x178 - 0x176];     // 0x176..0x177
    f32 mSavedHeadAngle;           // 0x178 saved move-head angle (restored via CfObject_setMoveHeadAngle)
    u32 mBdatRowIndex;             // 0x17C saved bdat row index
};

} // namespace cf

// Forward decl for the ctor's factory call (func_800BBC0C takes a cf::CfObject).
namespace cf { class CfObject; }

// Cross-unit imports (unmangled retail names; global scope keeps the MWCC
// symbol/reloc name unmangled at the call sites).
namespace cf { class CtrlMoveNpc; }

// Closest-point-on-segment projection helper (retail VecMath_IsNearSegXZ, defined
// in code_800A3B24.cpp); the retail symbol is an unmangled C name.
bool VecMath_IsNearSegXZ(const nw4r::math::VEC3& a, const nw4r::math::VEC3& b,
                   const nw4r::math::VEC3& c, float r2);
// FSqrt-style sqrt with nw4r assert (retail VecMath_SafeSqrtF).

// XZ-plane segment length helper (code_800A3B24.cpp).
f32 VecMath_LengthXZ(const ml::CVec3& v);
// Ground-probe walk helper (code_800A3B24.cpp); third arg is a packed flag word.
extern "C" int VecMath_GroundProbeDual(const ml::CVec3* self, ml::CVec3* out, s32 flags,
                             f32 f1, f32 f2);
// Position-region copy helper (retail ColiSetAxisBlockInverse). Same ABI as
// CfObjectMove.hpp / CfGimmickLock.hpp (void*, const float*).
extern "C" void ColiSetAxisBlockInverse(void* region, const float* vec);
// Battle-status position getter (retail CfObjectMove::getSubObj54): returns a Vec*
// (the character object's +0x54 sub-object) fed straight into PSVECMag.

// Unsigned-int -> double conversion scratch (MWCC 0x4330 idiom): build the
// 0x43300000-prefixed double on the stack, then subtract the magic constant
// lbl_eu_806666E8 instead of letting the compiler pool its own cookie.
union CtrlNpcCvtDbl {
    u32 w[2];   // w[0] = high word (big-endian)
    f64 d;
};

#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)

// Talk/page controller update helpers (CtrlNpc::updateTalk).
extern "C" int UIWin_PackHiLo(unsigned int arg0, int arg1);
#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern "C" void* Bdat_GetTable_AA34();
extern "C" void UIWin_CreateTalkWin(void* self, char* text, int flag);
extern "C" void UIWin_ShowTalkWindow(void* self);
// C++-linkage decl: MWCC mangles the call to findObjectById__Fi (actor id ->
// action source object; the result has a position getter at vtable +0xac).
void* findObjectById(int id);

// Addressable raw-column holder for CtrlNpc::updateTalk: full-word store of the
// getBdatStringColumnValue result, punned u8/u16 read on reload (retail's
// stw-then-lbz/lhz pairs around the column calls; same convention as
// CfEneColNarrow in CfObjectEne.hpp).
union NpcColNarrow {
    u32 w;
    u16 h;
    u8 b;
};

// bdat tables / strings used by CtrlNpc::updateTalk.
// The page-hint halfwords sprintf'd into the bdat file name.
extern u16 gmGlobalFlag42;
extern u32 gmPauseFlags;   // global flags word (sbss)
extern u16 gmGlobalFlag44;
extern const char* gNpcAutotalkColumnNames[];     // 6 per-kind column names
extern const char* gNpcTimeColumnNames[];     // per-row column names (index / 3)
extern const char* gNpcTimeColumnNamesAlt[];     // per-row column names (index / 3)

// Character-object factory called by the free-function ctor; defined in
// CfObjectModel.cpp (retail func_800BBC0C). extern "C" keeps the call reloc
// unmangled (plain C++ global decls get __F-suffix mangled at call sites).
// Signature matches the CfCam/CfCamEvent family form (void*(void*)) so the
// declarations coexist when those headers are visible; call sites cast.
extern "C" cf::CfObjectMove* func_800BBC0C(void* obj);
// Talk/page helper: takes the character object's mTarget0 word, returns a
// page id (unsigned compare at the call site).

extern "C" void beginNpcMove(cf::CtrlMoveNpc* self, const ml::CVec3* vec, f32 scale, f32 paramB);
extern "C" int NpcMove_DispatchState(cf::CtrlMoveNpc* self);
extern "C" void CtrlNpcSetupMoveAction(cf::CtrlNpc* npc, const ml::CVec3* vec,
                              f32 scale, f32 paramB);
extern "C" int VecMath_CircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, f32 f1, f32 f2);
// Store a movement-target position (raw word triple) and kick the character
// (CtrlNpc.cpp; called from CfObjectMove_advanceNpcTarget).
void CtrlNpcStoreTargetActivate(cf::CtrlNpc* npc, const cf::CtrlNpcVec3W* vec);
// Same-TU forward decl: keeps the call reloc from CtrlNpcAdvanceBehavior flat.
extern "C" int CtrlNpcApproachTarget(cf::CtrlNpc* npc);
// CfGameManager helpers: the retail symbols keep the Fv suffix but the real
// call sites pass arguments / read the return (same scheme as CTaskREvent.hpp),
// so C linkage emits the literal retail names at the call sites.
extern "C" u32 clearControllerState__Q22cf13CfGameManagerFv();
// Movement-timer helper defined in this TU (retail name unmangled); C linkage
// keeps the call reloc from CtrlNpcRestartTimerGated matching retail.
extern "C" void CtrlNpcRestartMoveTimer(cf::CtrlNpc* npc);

// Retail float constants (sdata2) referenced by the CtrlNpc unit.
extern const f32 lbl_eu_80666698;
extern const f32 lbl_eu_806666A4;
extern const f32 lbl_eu_806666A8;
extern const f32 lbl_eu_806666AC;
extern const f32 lbl_eu_806666B0;
extern const f32 lbl_eu_80666700;
extern const f32 lbl_eu_80666714;
// nw4r FSqrt warning strings (rodata).
// Global flags word (sbss) read by CtrlNpcCanAdvanceAction.
extern u32 gmPauseFlags;

// Per-action state-handler dispatch tables used by CtrlNpc::updateAction. Entries
// are {0, -1, handler} triples (MWCC __ptmf_scall layout), stored as raw words
// and invoked as (void(*)(CtrlNpc*))tbl[i*3+2] -- see the definitions in
// CtrlNpc.cpp.
extern const void* gNpcActionState1Handlers[];   // actions 1..2 handlers
extern const void* gNpcAnimMode16Handlers[];   // action 4 handlers
extern const void* gNpcAnimModeHandlers[];   // action 5 handlers
extern const void* gNpcActionState2Handlers[];   // action 3 handlers

// Search-helper helpers reached with CCtrlNpcChar::mSubObj98.
