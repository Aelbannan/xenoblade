#pragma once

#include <revolution/MTX.h>
#include "monolib/math/CVec3.hpp"

// Canonical C++ declarations for the math helpers defined in code_800A3B24.cpp.
void VecMath_RandomAngleOffset(ml::CVec3* out, int seed);
ml::CVec3* VecMath_NormalizeInPlace(ml::CVec3* v);
float VecMath_NormalizeRetMag(ml::CVec3* v);
float VecMath_SafeSqrtF(float x);
void VecMath_WrapAnglesPi(ml::CVec3* v);
bool VecMath_IsTurnLeftXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);

namespace cf { class CfObject; }

// Collision-shape tests against an object's raised centre (pos + (0,1,0)):
// each writes the pushed-out point to out (when given) and returns hit.
extern "C" int VecMath_SegSphereProbe(cf::CfObject* self, const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out,
                                      float radius);
extern "C" int VecMath_PushOutCircleXZ(cf::CfObject* self, nw4r::math::VEC3* point, float radius, ml::CVec3* out);
int VecMath_PushOutSphere(cf::CfObject* self, ml::CVec3* point, float radius, ml::CVec3* out);
extern "C" int VecMath_PushOutCylinder(cf::CfObject* self, const ml::CVec3& point, ml::CVec3* out, float radius,
                                       float h);
extern "C" int VecMath_PushOutBoxMtx(cf::CfObject* self, const ml::CVec3& a, const ml::CVec3& b, const Mtx mat,
                                     ml::CVec3* out);
