#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/code_800B06A4Api.hpp"
#include "kyoshin/CUIWindowManagerApi.hpp"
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

    // Per-busy-state handlers (dispatched through the gNpc*Handlers tables).
    typedef void (CtrlNpc::*Handler)();
    void fireAnimMode16C();
    void fireAnimMode16CorE();
    void fireAnimModeIdleE();
    void noop();
    void syncTargetFromPos();
    void turnToTarget();
    void updateMovement();
    void tickTimer();
    void restartMoveTimer();
    void advanceWaypoint();
    void restartTimerGated();
    void settleSearchModel();
    void setAction(u32 param);
    void setupMoveAction(const ml::CVec3* vec, f32 scale, f32 paramB);
    void setupAction(const ml::CVec3* vec, int val, f32 scale, f32 paramB);
    int canAdvanceAction() const;
    void storeTargetActivate(const ml::CVec3* vec);
    void armMoveTarget4(u32 val);
    void armMoveTarget5(int animMain, int animAlt1, int animAlt2);
    void setFlagActivate(u8 val);
    int approachTarget();
    void advanceBehavior();
    int isActive();

    CtrlMoveNpc mMove;             // 0x30..0xAB NPC move controller
    ml::CVec3 mSavedPos;           // 0xAC name-guess: saved character position
    s16 mWaitTimer;                // 0xB8 name-guess: random 64..191-frame countdown armed in turnToTarget, ticked in updateMovement
    s16 mTurnTimer;                // 0xBA name-guess: countdown ticked by tickTimer (expiry sets busy state 1); reloaded from field_DE when mWaitTimer expires
    s16 mWanderTimer;              // 0xBC name-guess: wander timer (creep/wait counter in advanceWaypoint)
    s16 mBusyState;                // 0xBE busy/action step state (indexes the per-action handler tables; advanced by the step handlers)
    u16 field_C0;                  // 0xC0
    u8 mCarryArmFlag;              // 0xC2 name-guess: set by setFlagActivate; latched into mCarryFlag on the next restartMoveTimer
    u8 mCarryFlag;                 // 0xC3 name-guess: forces the game-clock carry on the next restartMoveTimer
    u16 mWaypointIdx;              // 0xC4 current waypoint index into mTargets
    union {
        u16 mActWord;              // 0xC6 name-guess: packed pending-action word (see mActC6)
        struct {
            u16 mAction : 8;       // high byte: pending action id
            u16 mPending : 8;      // low byte: pending-move flag
        } mActC6;
    };
    ml::CVec3 mTargetPos;          // 0xC8 name-guess: approach-target position
    f32 field_D4;                  // 0xD4
    f32 mMoveFactor;               // 0xD8 name-guess: movement progress/speed factor fed to the character (CfObject_getMoveFactor mirror)
    u16 mArrivedFlag;              // 0xDC name-guess: set in setAction when within range of the saved position; forces clock carry in restartMoveTimer
    s16 field_DE;                  // 0xDE
    ml::CVec3 mTargets[8];         // 0xE0..0x13F movement targets (waypoints)
    u8 _padF8[0x158 - 0x140];      // 0x140..0x157
    f32 mEndHeading;               // 0x158 name-guess: final heading in degrees (360 = unspecified sentinel)
    u16 mTargetCount;              // 0x15C name-guess: waypoint count in mTargets
    u8 _pad15E[0x160 - 0x15E];     // 0x15E..0x15F
    u32 mWindowBegin;              // 0x160 name-guess: event-window begin (game-clock seconds)
    u32 mWindowEnd;                // 0x164 name-guess: event-window end (game-clock seconds)
    u16 mWindowFrames;             // 0x168 event-window length (frames)
    u16 mElapsedFrames;            // 0x16A elapsed movement time (frames*60 scale)
    s16 mAnimMain;                 // 0x16C name-guess: primary anim id (armMoveTarget5 animMain)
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

namespace cf { class CtrlMoveNpc; }


// Unsigned-int -> double conversion scratch (MWCC 0x4330 idiom): build the
// 0x43300000-prefixed double on the stack, then subtract the magic constant
// lbl_eu_806666E8 instead of letting the compiler pool its own cookie.
union CtrlNpcCvtDbl {
    u32 w[2];   // w[0] = high word (big-endian)
    f64 d;
};

#include "kyoshin/plugin/ocBdat.hpp"  // getBdatStringColumnValue (owner)

// Talk/page controller update helpers (CtrlNpc::updateTalk).
#include "kyoshin/cf/CtrlRemoteApi.hpp"
extern "C" void* Bdat_GetTable_AA34();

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

// Talk/page helper: takes the character object's mTarget0 word, returns a
// page id (unsigned compare at the call site).

// CfGameManager helpers: the retail symbols keep the Fv suffix but the real
// call sites pass arguments / read the return (same scheme as CTaskREvent.hpp),
// so C linkage emits the literal retail names at the call sites.

// nw4r FSqrt warning strings (rodata).
// Global flags word (sbss) read by canAdvanceAction.
extern u32 gmPauseFlags;

// Per-action busy-state handler tables used by CtrlNpc::updateAction.
extern cf::CtrlNpc::Handler gNpcActionState1Handlers[4];   // actions 1..2
extern cf::CtrlNpc::Handler gNpcAnimMode16Handlers[2];     // action 4
extern cf::CtrlNpc::Handler gNpcAnimModeHandlers[3];       // action 5
extern cf::CtrlNpc::Handler gNpcActionState2Handlers[3];   // action 3

// Search-helper helpers reached with CfObjectMove::mSubObj98.
