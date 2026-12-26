#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

class IEffectAct;
namespace nw4r {
namespace math {
struct MTX34;
} // namespace math
} // namespace nw4r

// Effect-act joint reference (0x0C): an effect act, the joint name it is
// looked up by (IEffectAct::getNodeMtx) and the resolved joint
// matrix.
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
