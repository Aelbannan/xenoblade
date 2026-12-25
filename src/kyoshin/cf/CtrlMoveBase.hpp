#pragma once

#include "monolib/scn/code_804BD8E8.hpp"
#include <types.h>
#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"
#include "monolib/coli/CColiProc.hpp"
#include "monolib/scn/UnkClass_8047CD0C.hpp"
#include "monolib/scn/UnkClass_8047D2AC.hpp"
#include "kyoshin/cf/CtrlBase.hpp"


namespace cf {

    class CfObject; 

    // Collision callback for the enemy/PC wall-steer probes (retail RTTI
    // "cf::CtrlEneAiCall"); one static instance, sEneColiProbeBuffer.
    class CtrlEneAiCall : public CColiProc {
    public:
        virtual void Update(u32 id);
    };

    // Moves an object for its controller. Shared by the party, NPC and enemy movement
    // (CtrlMovePC, CtrlMoveEne).
    class CtrlMoveBase {
    public:
        CtrlMoveBase(CtrlBase* dataPtr);

        int updateMove(ml::CVec3* out, const ml::CVec3* src, int lerp, int probeGround);
        int seekTo(ml::CVec3* out, u8* outFlag, const ml::CVec3* src, int lerp);
        void aimMove(ml::CVec3* dst, const ml::CVec3* src, int lerp);
        void syncPosition();
        void releaseWalkNode();
        void clearMoveFlags();
        void setFacing(const ml::CVec3* vec, f32 speed);
        void chaseTarget(ml::CVec3* dst, const ml::CVec3* src);
        void lerpVelocity(ml::CVec3* dir);
        void clearNodeFlags();
        void setNodeSpeed(f32 speed);
        int requestCachedRoute(ml::CVec3* out, const ml::CVec3* target, f32 range);
        int swayMove(ml::CVec3* out);
        int followRoute(const ml::CVec3* src, int stepMode);
        int dispatchScnCmd();
        int queryWalkPair(ml::CVec3* out);
        inline bool ensureWalkNode();
        inline bool walkToward(const ml::CVec3* goal, int mode);

        ml::CVec3 mHomePos;    // 0x00 where the object started
        ml::CVec3 mPosition;   // 0x0C goal of the current step
        ml::CVec3 mVelocity;   // 0x18 current course (horizontal unit vector)
        ml::CVec3 mRouteDir;   // 0x24 direction found by the last route search
        CWalkerNode* mWalker;  // 0x30 walk node (from the map's pool)
        CtrlBase* mCtrl;       // 0x34 controller this one works for
        f32 mClearance;        // 0x38 name-guess: distance passed to the walk node
        f32 mTurnRate;         // 0x3C share of a course change taken per update
        // 0x1 mHomePos is set, 0x2 no ground ahead, 0x4 mRouteDir is valid, 0x8 sways to the
        // left instead of the right
        u16 mBaseFlags;        // 0x40
        u16 mDetourFrames;     // 0x42 updates left on a course the walk node chose as detour
        u8 mRouteCacheFrames;  // 0x44 updates mRouteDir has been used
        u8 mSwayFrames;        // 0x45 updates until the next side is drawn
        u8 field_0x46[2];      // 0x46

        // Declared after the data so MWCC places the vptr at +0x48.
        // Called once by syncPosition, when the object starts. Empty in the base.
        virtual void initMove();
    };
} // namespace cf

extern cf::CtrlEneAiCall sEneColiProbeBuffer;

// Canonical declarations for the free helpers defined in CtrlMoveBase.cpp.
// Forward declarations keep the caller TUs independent of the defining TU's
// private view types.
