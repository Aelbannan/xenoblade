#pragma once

#include "monolib/math/CVec3.hpp"

namespace ml {
    // Axis-aligned box, used by CScnItemModel (that this is retail's CAABB is a guess).
    // An array of two points because CScnItemModelNw4r::updateShadowPos picks the
    // components of each corner from them by index.
    class CAABB {
    public:
        CAABB() {
            mPoints[0].set(0.0f, 0.0f, 0.0f);
            mPoints[1].set(0.0f, 0.0f, 0.0f);
        }

        CVec3 mPoints[2]; //0x0 minimum, maximum
    };
} //namespace ml
