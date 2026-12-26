#pragma once

#include "monolib/scn/ScnColi.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/CColiProc.hpp"
#include "monolib/scn/CWalkerSet.hpp"
#include "monolib/scn/CWalker.hpp"
#include "kyoshin/cf/CtrlBase.hpp"


namespace cf {

    // Collision callback of the wall probes. The only instance is sEneColiProbeBuffer.
    class CtrlEneAiCall : public CColiProc {
    public:
        virtual void Update(u32 id);
    };

    // Moves an object for its controller. Shared by the party, NPC and enemy movement
    // (CtrlMovePC, CtrlMoveEne).
    class CtrlMoveBase {
    public:
        // name-guess: bits of mBaseFlags, named after their use.
        enum BaseFlag {
            BASE_HOME_SET = 0x1, // mHomePos is set
            BASE_NO_GROUND = 0x2, // no ground ahead
            BASE_AWAY_POS_SET = 0x4, // mAwayPos is set
            BASE_SWAY_LEFT = 0x8 // sways to the left instead of the right
        };

        CtrlMoveBase(CtrlBase* dataPtr);

        int updateMove(ml::CVec3* out, const ml::CVec3* goal, int lerp, int probeGround);
        int seekTo(ml::CVec3* out, u8* outStraight, const ml::CVec3* goal, int lerp);
        void aimMove(ml::CVec3* dst, const ml::CVec3* goal, int lerp);
        void syncPosition();
        void releaseWalker();
        void clearMoveFlags();
        void moveAlong(const ml::CVec3* dir, f32 rate);
        void turnCourseTo(ml::CVec3* dst, const ml::CVec3* goal);
        void turnCourse(ml::CVec3* dir);
        void clearWalkerRoute();
        void setHeightMargin(f32 margin);
        int findPlaceAwayFrom(ml::CVec3* out, const ml::CVec3* target, f32 distance);
        int swayMove(ml::CVec3* out);
        bool canWalkTo(const ml::CVec3* goal, int straight);
        bool isOnWalkGraph();
        int findGoalNode(ml::CVec3* pos);
        inline bool ensureWalker();
        inline bool canReach(const ml::CVec3* goal, int straight);
        ml::CVec3* getPos();

        ml::CVec3 mHomePos;      // 0x00 where the object started
        ml::CVec3 mWalkGoal;     // 0x0C goal of the walk (CtrlMoveEne)
        ml::CVec3 mCourse;       // 0x18 current course (horizontal unit vector)
        ml::CVec3 mAwayPos;      // 0x24 place that findPlaceAwayFrom found last
        CWalker* mWalker;    // 0x30 finds the way (from the map's pool)
        CtrlBase* mCtrl;         // 0x34 controller this one works for
        f32 mMaxDrop;            // 0x38 name-guess: how far down a step of the way may lead
        f32 mTurnRate;           // 0x3C share of a course change taken per update
        u16 mBaseFlags;          // 0x40 BaseFlag
        u16 mDetourFrames;       // 0x42 updates left to keep the course down from a step
        u8 mAwayPosFrames;       // 0x44 updates mAwayPos has been kept
        u8 mSwayFrames;          // 0x45 updates until the next side is drawn
        u8 pad_46[2];          // 0x46

        // Called once by syncPosition, when the object starts. Empty in the base. Declared behind the data, as the
        // vtable pointer is at 0x48.
        virtual void initMove();
    };
} // namespace cf

extern cf::CtrlEneAiCall sEneColiProbeBuffer;
