#ifndef NW4R_MATH_CAPSULE_H
#define NW4R_MATH_CAPSULE_H
#include <nw4r/types_nw4r.h>

#include <nw4r/math/math_types.h>

// Capsules of math_geometry.cpp. Kept out of math_geometry.h: declaring them there
// renumbers snd_SoundPlayer's compiler-generated names away from retail.
namespace nw4r {
namespace math {

struct SEGMENT3 {
    VEC3 a; // at 0x0
    VEC3 b; // at 0xC
};

struct CAPSULE {
    SEGMENT3 segment; // at 0x0
    f32 radius;       // at 0x18
};

bool IntersectionCapsule(const CAPSULE* pCapsule0, const CAPSULE* pCapsule1);

} // namespace math
} // namespace nw4r

#endif
