#pragma once

namespace cf { class CfObjectMove; }
#include "kyoshin/cf/CfCamSymbols.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CfObjectManagerApi.hpp"
#include "kyoshin/CUIWindowManager.hpp"
#include "libs/monolib/src/scn/CScnItemModel.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include "kyoshin/cf/object/CObjectState.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "kyoshin/cf/CtrlBase.hpp"
#include "kyoshin/cf/CtrlMoveNpc.hpp"

namespace cf { class CActParamAnimGame; }

namespace cf {

// The controller of an NPC: moves it and lets it talk.
class CtrlNpc : public CtrlBase {
public:
    // name-guess: bits of mCtrlFlags, set when a motion of the script (loopMotion, corpMotion) is left near its place.
    enum CtrlFlag {
        CTRL_CORP_MOTION_ENDS = 0x8, // then plays mAnimAlt2
        CTRL_MOTION_ENDS = 0x10 // waits until it may walk again
    };

    CtrlNpc(CfObject* owner);
    virtual ~CtrlNpc();
    virtual void updateInput();         // 0x0C
    virtual bool isMoveAngleAbsolute();              // 0x10
    virtual void updateAction();        // 0x58
    virtual void updateTalk();          // 0x5C

    // Per-busy-state handlers (dispatched through the gNpc*Handlers tables).
    typedef void (CtrlNpc::*Handler)();
    void startMainMotion();  // name-guess
    void startMainOrAltMotion();  // name-guess
    void startAltMotion();  // name-guess
    void noop();
    void syncTargetFromPos();
    void turnToTarget();
    void updateMovement();
    void tickTimer();
    void restartMoveTimer();
    void advanceWaypoint();
    void restartTimerGated();
    void settleSearchModel();
    void setMoveMode(u32 mode);
    void movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, f32 angle);
    void setupMoveAction(const ml::CVec3* vec, f32 scale, f32 paramB);
    void moveTo(const ml::CVec3* vec, f32 scale, f32 paramB, bool run);
    bool isMoveEnd() const;
    void initWalk(const ml::CVec3* vec);
    void loopMotion(u32 val);
    void corpMotion(int animMain, int animAlt1, int animAlt2);
    void setScheduleType(u8 val);
    int approachTarget();
    void advanceBehavior();
    bool isActive();

    CtrlMoveNpc mMove;             // 0x30..0xAB NPC move controller
    ml::CVec3 mSavedPos;           // 0xAC name-guess: saved character position
    s16 mWaitTimer;                // 0xB8 name-guess: random 64..191-frame countdown armed in turnToTarget, ticked in updateMovement
    s16 mTurnTimer;                // 0xBA name-guess: countdown ticked by tickTimer (expiry sets busy state 1); reloaded from mWalkIdleTime when mWaitTimer expires
    s16 mWanderTimer;              // 0xBC name-guess: wander timer (creep/wait counter in advanceWaypoint)
    s16 mBusyState;                // 0xBE busy/action step state (indexes the per-action handler tables; advanced by the step handlers)
    u16 mMoveMode;                 // 0xC0 name-guess: 0..2 set by script moveMode, 3 movePoints, 4 loopMotion, 5 corpMotion, 6 moveTo
    u8 mCarryArmFlag;              // 0xC2 name-guess: set by setScheduleType; latched into mCarryFlag on the next restartMoveTimer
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
    f32 mWalkRadius;               // 0xD4 distance the npc walks around in (script walkR)
    f32 mMoveFactor;               // 0xD8 name-guess: movement progress/speed factor fed to the character (getMoveSpeedRate mirror)
    u16 mArrivedFlag;              // 0xDC name-guess: set in setMoveMode when within range of the saved position; forces clock carry in restartMoveTimer
    s16 mWalkIdleTime;             // 0xDE frames it stands between two walks (script walkIdleTime)
    ml::CVec3 mTargets[10];        // 0xE0..0x157 waypoints
    f32 mEndHeading;               // 0x158 name-guess: final heading in degrees (360 = unspecified sentinel)
    u16 mTargetCount;              // 0x15C name-guess: waypoint count in mTargets
    u8 _pad15E[0x160 - 0x15E];     // 0x15E..0x15F
    u32 mWindowBegin;              // 0x160 name-guess: event-window begin (game-clock seconds)
    u32 mWindowEnd;                // 0x164 name-guess: event-window end (game-clock seconds)
    u16 mWindowFrames;             // 0x168 event-window length (frames)
    u16 mElapsedFrames;            // 0x16A elapsed movement time (frames*60 scale)
    s16 mAnimMain;                 // 0x16C name-guess: primary anim id (corpMotion animMain)
    s16 mAnimAlt1;                 // 0x16E name-guess: alternate anim id 1 (animAlt1)
    s16 mAnimAlt2;                 // 0x170 name-guess: alternate anim id 2 (animAlt2)
    u16 mHeadingTrackFlag;         // 0x172 name-guess: talk-heading tracking active (saved heading not yet reached)
    u16 mSavedAnimPage;            // 0x174 name-guess: saved talk anim page id fed back via startAct
    u8 _pad176[0x178 - 0x176];     // 0x176..0x177
    f32 mSavedHeadAngle;           // 0x178 saved move-head angle (restored via setRotY)
    u32 mBdatRowIndex;             // 0x17C saved bdat row index
};

} // namespace cf

// Forward decl for the ctor's factory call (getMoveObject takes a cf::CfObject).
namespace cf { class CfObject; }

namespace cf { class CtrlMoveNpc; }


#include "kyoshin/plugin/ocBdat.hpp"

// Talk/page controller update helpers (CtrlNpc::updateTalk).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// bdat tables / strings used by CtrlNpc::updateTalk.
// The page-hint halfwords sprintf'd into the bdat file name.
extern const char* gNpcAutotalkColumnNames[];     // 6 per-kind column names
extern const char* gNpcTimeColumnNames[];     // per-row column names (index / 3)
extern const char* gNpcTimeColumnNamesAlt[];     // per-row column names (index / 3)


// Per-action busy-state handler tables used by CtrlNpc::updateAction.
extern cf::CtrlNpc::Handler gNpcActionState1Handlers[4];   // actions 1..2
extern cf::CtrlNpc::Handler gNpcAnimMode16Handlers[2];     // action 4
extern cf::CtrlNpc::Handler gNpcAnimModeHandlers[3];       // action 5
extern cf::CtrlNpc::Handler gNpcActionState2Handlers[3];   // action 3

// Search-helper helpers reached with CfObjectMove::mModel.
