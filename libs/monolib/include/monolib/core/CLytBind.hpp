#pragma once

#include <types.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"

class IEffectAct;
struct CSchedule;
struct EffectScene;
namespace nw4r {
namespace math {
struct MTX34;
} // namespace math
} // namespace nw4r

// Effect-act joint reference (0x0C): an effect act, the joint name it is
// looked up by (IEffectAct::getNodeMtx) and the resolved joint
// matrix. The out-of-line ctor and the four helpers are core/GradBands.cpp
// (retail keeps them together right after DbgZeroTriple's address).
struct CAnimPlayerRef {
    CAnimPlayerRef();

    void bind(IEffectAct* act, const char* name);
    void attach(IEffectAct* act);
    bool getRotMtx(nw4r::math::MTX34* out);
    s32 getPos(ml::CVec3* out) const;

    IEffectAct* mAct;         // 0x00
    const char* mName;        // 0x04
    nw4r::math::MTX34* mMtx;  // 0x08
};

// Layout/effect bind object (0x48 bytes). Binds a transform source - its
// schedule's world matrix, the scene camera, an explicit EffectScene matrix or
// an effect-act joint - according to a type code and caches the resolved
// matrix. Driven by the helpers in core/CLytBind.cpp; embedded twice in
// every effect object (CEffectObj::mLink0 / mLink1) and trail (CETrail), once
// in EffectScene.
struct CLytBind {
    // name-guess: what the matrix follows
    enum BindType {
        BIND_SCHEDULE = 0,      // position and angles of the schedule
        BIND_PARENT_NODE = 6,   // EffectScene::mBindMtx
        BIND_CAMERA = 11,
        BIND_SCREEN_POS = 16,   // like BIND_SCHEDULE, on the screen: the position is fitted to its width
        BIND_SCREEN = 17,       // the same, the size is fitted, too
        BIND_ACT = 21,          // CSchedule::mAct
        BIND_TARGET_ACT = 22,   // CSchedule::mTargetAct
        BIND_ACT_JOINT = 26,    // a joint of mAct
        BIND_TARGET_JOINT = 27  // a joint of mTargetAct
    };

    CLytBind() {}

    void setup(CSchedule* sched, s32 type, const char* name, bool flag);
    void refreshPlayer();
    void refreshMatrix(EffectScene* src);
    void refreshTrans(EffectScene* src);
    bool canResolveTarget();
    const ml::CMat34& getMtx() const { return mMtx; }

    // Translation column of the bound matrix. CETrail::updateGeom loads it z, y, x
    // (CVec3 ctor arguments, evaluated right to left) into one by-value result.
    ml::CVec3 getTrans() const { return ml::CVec3(mMtx.m[0][3], mMtx.m[1][3], mMtx.m[2][3]); }

    s32 mType;              // 0x00 BindType
    CSchedule* mSchedule;   // 0x04
    u8 mFlag;               // 0x08
    u8 mPad09[3];
    CAnimPlayerRef mPlayer; // 0x0C
    ml::CMat34 mMtx;        // 0x18: resolved bind matrix
};
