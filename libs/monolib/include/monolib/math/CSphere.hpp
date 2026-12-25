#pragma once

#include "monolib/math/CVec3.hpp"
#include <nw4r/math/math_geometry.h>

namespace ml {
    // name-guess, after CPlane and CAABB: a point and a radius, laid out as nw4r's SPHERE, which the
    // view test of CScnItemCameraNw4r reads.
    struct CSphere {
        CSphere(float x, float y, float z, float radius) : mCenter(x, y, z), mRadius(radius){
        }

        operator const nw4r::math::SPHERE*() const {
            return (const nw4r::math::SPHERE*)this;
        }

        CVec3 mCenter; //0x0
        float mRadius; //0xC
    };
} //namespace ml
