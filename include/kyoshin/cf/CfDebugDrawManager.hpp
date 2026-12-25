#pragma once

#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"

namespace cf {

// Draws the shapes of the collision for debugging.
class CfDebugDrawManager {
public:
    static void renderSphere(const ml::CVec3* center, float radius);
    // Shared cylinder/capsule body: capsule == false shrinks the radius.
    static void renderCylinder(const ml::CVec3* start, const ml::CVec3* end, const ml::CCol4* col,
                               bool capsule, float radius);
    static void renderCylinder(const ml::CVec3* start, const ml::CVec3* end, const ml::CCol4* col,
                               float radius);
    static void renderCapsule(const ml::CVec3* start, const ml::CVec3* end, const ml::CCol4* col,
                              float radius);
};

} // namespace cf
