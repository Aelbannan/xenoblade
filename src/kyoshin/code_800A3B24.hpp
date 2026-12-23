#pragma once

#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"

// Canonical C++ declarations for the math helpers defined in code_800A3B24.cpp.
ml::CVec3 VecMath_RandomAngleOffset(int seed);
ml::CVec3* VecMath_NormalizeInPlace(ml::CVec3* v);
float VecMath_NormalizeRetMag(ml::CVec3* v);
float VecMath_SafeSqrtF(float x);
void VecMath_WrapAnglesPi(ml::CVec3* v);
bool VecMath_IsTurnLeftXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);
float VecMath_LengthXZ(const ml::CVec3& v);
bool VecMath_IsNearSegXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float r2);
// Closest point on segment ab to c: writes the segment parameter to outT and the
// point to out, returns the squared distance.
float VecMath_ClosestPtSeg(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float* outT, ml::CVec3* out);
bool VecMath_PushApartCircles(const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out, float r1, float r2);
// Retail C-linkage interpolators: out = lerp(a, b, t) and the Catmull-Rom
// segment p1..p2 at t.
extern "C" void VecMath_LerpVec(ml::CVec3* out, const ml::CVec3& a, const ml::CVec3& b, float t);
extern "C" void VecMath_CatmullRom(ml::CVec3* out, const ml::CVec3& p0, const ml::CVec3& p1,
                                   const ml::CVec3& p2, const ml::CVec3& p3, float t);

namespace cf { class CfObject; }

// Collision-shape tests against an object's raised centre (pos + (0,1,0)):
// each writes the pushed-out point to out (when given) and returns hit.
int VecMath_SegSphereProbe(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out,
                                      float radius);
int VecMath_PushOutCircleXZ(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out);
int VecMath_PushOutSphere(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out);
int VecMath_PushOutCylinder(cf::CfObject* obj, const ml::CVec3& point, ml::CVec3* out, float radius,
                                       float h);
int VecMath_PushOutBoxMtx(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, const ml::CMat34* mat,
                                     ml::CVec3* out);
int VecMath_CircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, float r1, float r2);
// Downward ground probe from a (raised 1.5): writes the snapped point to b, returns
// nonzero when the probe stayed on ground.
int VecMath_GroundProbeDown(const ml::CVec3* a, ml::CVec3* b, int filter, float f, float g);
int VecMath_GroundProbeDual(const ml::CVec3* pos, ml::CVec3* out, s32 flags, f32 f1, f32 f2);
