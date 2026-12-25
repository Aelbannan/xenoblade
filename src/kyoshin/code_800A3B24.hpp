#pragma once

#include <revolution/MTX.h>
#include "monolib/math/CMat34.hpp"
#include "monolib/math/CVec3.hpp"

// Canonical C++ declarations for the math helpers defined in code_800A3B24.cpp.
ml::CVec3 randomAngleOffset(int seed);
ml::CVec3* normalizeInPlace(ml::CVec3* v);
float normalizeReturnLength(ml::CVec3* v);
float safeSqrtF(float x);
void wrapAnglesPi(ml::CVec3* v);
bool isTurnLeftXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c);
float lengthXZ(const ml::CVec3& v);
bool isNearSegmentXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float r2);
// Closest point on segment ab to c: writes the segment parameter to outT and the
// point to out, returns the squared distance.
float closestPointOnSegment(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float* outT, ml::CVec3* out);
bool pushApartCircles(const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out, float r1, float r2);
// Retail C-linkage interpolators: out = lerp(a, b, t) and the Catmull-Rom
// segment p1..p2 at t.
void lerpVec(ml::CVec3* out, const ml::CVec3& a, const ml::CVec3& b, float t);
void catmullRom(ml::CVec3* out, const ml::CVec3& p0, const ml::CVec3& p1,
                                   const ml::CVec3& p2, const ml::CVec3& p3, float t);

namespace cf { class CfObject; }

// Collision-shape tests against an object's raised centre (pos + (0,1,0)):
// each writes the pushed-out point to out (when given) and returns hit.
int probeSegmentSphere(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out,
                                      float radius);
int pushOutCircleXZ(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out);
int pushOutSphere(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out);
int pushOutCylinder(cf::CfObject* obj, const ml::CVec3& point, ml::CVec3* out, float radius,
                                       float h);
int pushOutBoxMtx(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, const ml::CMat34* mat,
                                     ml::CVec3* out);
int isCircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, float r1, float r2);
// Downward ground probe from a (raised 1.5): writes the snapped point to b, returns
// nonzero when the probe stayed on ground.
int probeGroundDown(const ml::CVec3* a, ml::CVec3* b, int filter, float f, float g);
int probeGroundDual(const ml::CVec3* pos, ml::CVec3* out, s32 flags, f32 f1, f32 f2);
