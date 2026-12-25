#pragma once

#include "monolib/math/CVec3.hpp"
#include <nw4r/math/math_capsule.h>

namespace ml {
    //name-guess: nw4r's CAPSULE with CVec3 ends. CViewBlockers::markBlockers fills the
    //ends with CVec3's word copies, nw4r's VEC3 would copy them as floats.
    struct CCapsule {
        CCapsule(const CVec3& start, const CVec3& end, float radius){
            this->start = start;
            this->end = end;
            this->radius = radius;
        }

        operator const nw4r::math::CAPSULE*() const {
            return reinterpret_cast<const nw4r::math::CAPSULE*>(this);
        }

        CVec3 start; //0x0
        CVec3 end; //0xC
        float radius; //0x18
    };
} //namespace ml
