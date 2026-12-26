#pragma once

#include <types.h>
#include "monolib/core/CAnimPlayerRef.hpp"
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"

struct CSchedule;
struct EffectNode;

// What an effect hangs on (0x48 bytes). Binds a transform source - its
// schedule's world matrix, the scene camera, an explicit EffectNode matrix or
// an effect-act joint - according to a type code and caches the resolved
// matrix. Driven by the helpers in core/CLytBind.cpp; embedded twice in
// every effect object (CEffectObj::mSourceBind / mTargetBind) and trail (CETrail), once
// in EffectNode.
struct CLytBind {
    // name-guess: what the matrix follows
    enum BindType {
        BIND_SCHEDULE = 0,      // position and angles of the schedule
        BIND_PARENT_NODE = 6,   // EffectNode::mBindMtx
        BIND_CAMERA = 11,
        BIND_SCREEN_POS = 16,   // like BIND_SCHEDULE, on the screen: the position is fitted to its width
        BIND_SCREEN = 17,       // the same, the size is fitted, too
        BIND_ACT = 21,          // CSchedule::mAct
        BIND_TARGET_ACT = 22,   // CSchedule::mTargetAct
        BIND_ACT_JOINT = 26,    // a joint of mAct
        BIND_TARGET_JOINT = 27  // a joint of mTargetAct
    };

    CLytBind() {}

    void setup(CSchedule* sched, s32 type, const char* name, bool yawOnly);
    void refreshPlayer();
    void refreshMatrix(EffectNode* src);
    void refreshTrans(EffectNode* src);
    bool canResolveTarget();
    const ml::CMat34& getMtx() const { return mMtx; }

    // Translation column of the bound matrix. CETrail::addPoints loads it z, y, x
    // (CVec3 ctor arguments, evaluated right to left) into one by-value result.
    ml::CVec3 getTrans() const { return ml::CVec3(mMtx.m[0][3], mMtx.m[1][3], mMtx.m[2][3]); }

    s32 mType;              // 0x00 BindType
    CSchedule* mSchedule;   // 0x04
    u8 mYawOnly;            // 0x08: BIND_CAMERA: takes over only the turn about y
    u8 mPad09[3];
    CAnimPlayerRef mPlayer; // 0x0C
    ml::CMat34 mMtx;        // 0x18: resolved bind matrix
};
