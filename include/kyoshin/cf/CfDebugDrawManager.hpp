#pragma once

#include "monolib/math/CCol4.hpp"
#include "monolib/math/CVec3.hpp"

namespace cf {

// Debug shape renderer for collision volumes. Every entry is static: the
// shape geometry is passed by pointer and the radius in f1.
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
