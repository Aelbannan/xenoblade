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

    // Steps of the movements (the gNpc*Steps tables).
    typedef void (CtrlNpc::*Handler)();
    void startMainMotion();  // name-guess
    void startMainOrAltMotion();  // name-guess
    void startAltMotion();  // name-guess
    void noop();
    void setWalkCenter();
    void turnToWalk();
    void walkAround();
    void standAround();
    void placeOnPath();
    void followPath();
    void waitPathEnd();
    void resetFadingModel();
    void setMoveMode(u32 mode);
    void movePoints(u32 begin, u32 end, int count, const ml::CVec3* points, f32 angle);
    void startRun(const ml::CVec3* vec, f32 time, f32 angle);
    void moveTo(const ml::CVec3* vec, f32 time, f32 angle, bool run);
    bool isMoveEnd() const;
    void initWalk(const ml::CVec3* vec);
    void loopMotion(u32 val);
    void corpMotion(int animMain, int animAlt1, int animAlt2);
    void setScheduleType(u8 val);
    int runToPoint();
    void updateMoveTo();
    bool isActive();

    CtrlMoveNpc mMove;             // 0x30..0xAB NPC move controller
    ml::CVec3 mSavedPos;           // 0xAC name-guess: where the motion of the script began, or the position in the last update on a path
    s16 mWalkTimer;                // 0xB8 name-guess: frames left to walk (64 to 191)
    s16 mIdleTimer;                // 0xBA name-guess: frames left to stand between two walks; while it walks, those until it is stopped outside its radius
    s16 mWallTimer;              // 0xBC name-guess: on a walk: frames left after it met a wall; on a path: frames it was held by one
    s16 mStep;                // 0xBE step of the movement, index into its gNpc*Steps table
    u16 mMoveMode;                 // 0xC0 CfObjectMove::MoveMode
    u8 mScheduleType;              // 0xC2 set by the script (setScheduleType); not 0: the next path starts late, see mStartsPathNow
    u8 mStartsPathNow;                 // 0xC3 name-guess: the path starts at the present minute, not at the full hour
    u16 mPointIndex;              // 0xC4 point of mPoints it walks to
    u16 mRuns : 8;                 // 0xC6 name-guess: moveTo runs straight to the point, without the walk map
    u16 mIsWalkPaused : 8;         // 0xC7 name-guess: stands on its path until it has turned
    ml::CVec3 mWalkCenter;          // 0xC8 name-guess: centre of the walks
    f32 mWalkRadius;               // 0xD4 distance the npc walks around in (script walkR)
    f32 mMoveFactor;               // 0xD8 name-guess: share of the run speed to walk with
    u16 mIsNearSavedPos;              // 0xDC name-guess: left the motion of the script near mSavedPos, the next path starts there
    s16 mWalkIdleTime;             // 0xDE frames it stands between two walks (script walkIdleTime)
    ml::CVec3 mPoints[10];        // 0xE0 points of the path
    f32 mEndHeading;               // 0x158 name-guess: heading at the end in degrees, 360 to keep the last one
    u16 mPointCount;              // 0x15C used points of mPoints
    u8 _pad15E[0x160 - 0x15E];     // 0x15E..0x15F
    u32 mWindowBegin;              // 0x160 name-guess: hour of the day the path starts at; startRun: the present frame
    u32 mWindowEnd;                // 0x164 name-guess: hour of the day the path ends at
    u16 mWindowMinutes;             // 0x168 name-guess: the time between them in minutes
    u16 mElapsedMinutes;            // 0x16A name-guess: minutes since mWindowBegin
    s16 mAnimMain;                 // 0x16C name-guess: action of loopMotion and corpMotion
    s16 mAnimAlt1;                 // 0x16E name-guess: action that follows mAnimMain
    s16 mAnimAlt2;                 // 0x170 name-guess: action when corpMotion ends
    u16 mIsHeadingSaved;         // 0x172 name-guess: mSavedHeadAngle is set
    u16 mSavedActId;            // 0x174 name-guess: action before it turned to talk, played again afterwards
    u8 _pad176[0x178 - 0x176];     // 0x176..0x177
    f32 mSavedHeadAngle;           // 0x178 heading before it turned to talk
    u32 mMutterRow;             // 0x17C row of the line the NPC says on its own
};

} // namespace cf

namespace cf { class CtrlMoveNpc; }


#include "kyoshin/plugin/ocBdat.hpp"

// Talk/page controller update helpers (CtrlNpc::updateTalk).
#include "kyoshin/cf/CtrlRemoteApi.hpp"

// bdat tables / strings used by CtrlNpc::updateTalk.
extern const char* gNpcAutotalkColumnNames[];     // 6 per-kind column names
extern const char* gNpcTimeColumnNames[];     // per-row column names (index / 3)
extern const char* gNpcTimeColumnNamesAlt[];     // per-row column names (index / 3)


// Steps of the movements, used by CtrlNpc::updateAction.
extern cf::CtrlNpc::Handler gNpcWalkSteps[4];   // MOVE_MODE_WALK, MOVE_MODE_WALK_AND_STAND
extern cf::CtrlNpc::Handler gNpcLoopMotionSteps[2];     // MOVE_MODE_LOOP_MOTION
extern cf::CtrlNpc::Handler gNpcCorpMotionSteps[3];       // MOVE_MODE_CORP_MOTION
extern cf::CtrlNpc::Handler gNpcMovePointsSteps[3];   // MOVE_MODE_POINTS

