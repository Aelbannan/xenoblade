// Auto-scaffolded catalog TU for kyoshin/code_800A3B24
// Replace stubs with high-level C/C++ during decomp.

#include "monolib/scn/code_804BD8E8.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CfDebugDrawManager.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MTRand.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"  // H3 label-owner decl (gmScene; gmGameFlags)
#include "monolib/math/FloatUtils.hpp"  // H3 label-owner decl (ml::epsilon)
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/coli/code_804B2FF0.hpp"

// Scene/view globals consumed by the debug-draw setup helper.
class CScn;
class CView;
extern CView* gmCurrentView;

ml::CVec3 VecMath_RandomAngleOffset(int seed) {
    // Quarter turns, taken in rotation so that successive points spread around the circle.
    static u8 quarter;
    static float offsets[4] = {0.0f, ml::pi, ml::halfpi, 3.0f * ml::halfpi};
    ml::MTRand* rand = ml::MTRand::getInstance();
    // Random angle in [0, 8066A200) plus one of the four table offsets.
    float angle = ml::halfpi * rand->randFloat() + offsets[quarter];
    float rnd = rand->randFloat1();
    float fseed = (float)seed;
    quarter = (quarter + 1) & 3;
    // Radius scaled by the caller's seed; the point lies on the XZ plane.
    float radius = fseed * rnd;
    ml::CVec3 out;
    out.x = radius * nw4r::math::CosRad(angle);
    out.z = radius * nw4r::math::SinRad(angle);
    out.y = 0.0f;
    return out;
}

ml::CVec3* VecMath_NormalizeInPlace(ml::CVec3* v) {
    // Normalize v in place and return it; a (near-)zero v is left as it is.
    if (!v->isZero()) {
        v->normalizeSub();
    }
    return v;
}

float VecMath_NormalizeRetMag(ml::CVec3* v) {
    // Normalize v in place; returns the magnitude (0.0f if v is (near-)zero).
    float mag = 0.0f;
    if (!v->isZero()) {
        mag = v->length();
        nw4r::math::VEC3Scale(*v, *v, 1.0f / mag);
    }
    return mag;
}

float VecMath_LengthXZ(const ml::CVec3& v) {
    // XZ-plane length (0 for (near-)zero vectors).
    float len = 0.0f;
    if (!v.isZero()) {
        len = v.getLengthXZ();
    }
    return len;
}

float VecMath_SafeSqrtF(float x) {
    // Sqrt for positive inputs; warns on negatives (nw4r FSqrt assert) and
    // returns 0 for non-positive or near-zero inputs.
    if (ml::math::abs(x) > ml::epsilon) {
        return nw4r::math::FSqrt(x);
    }
    return 0.0f;
}

void VecMath_WrapAnglesPi(ml::CVec3* v) {
    // Wrap each component into (-pi, pi] using the pi / 2*pi constants.
    float x = v->x;
    while (ml::pi <= x) x -= ml::tau;
    while (x < -ml::pi) x += ml::tau;
    v->x = x;
    float y = v->y;
    while (ml::pi <= y) y -= ml::tau;
    while (y < -ml::pi) y += ml::tau;
    v->y = y;
    float z = v->z;
    while (ml::pi <= z) z -= ml::tau;
    while (z < -ml::pi) z += ml::tau;
    v->z = z;
}

bool VecMath_IsTurnLeftXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c) {
    // True when the Y component of (b-a) x (c-a) is positive.
    ml::CVec3 ab = b - a;
    ml::CVec3 ac = c - a;
    return ab.z * ac.x - ab.x * ac.z > 0.0f;
}

extern "C" void VecMath_LerpVec(ml::CVec3* out, const ml::CVec3& a, const ml::CVec3& b, float t) {
    // Linear interpolation: out = a + (b - a) * t.
    ml::CVec3 res = a + (b - a) * t;
    *out = res;
}

extern "C" void VecMath_CatmullRom(ml::CVec3* out, const ml::CVec3& p0, const ml::CVec3& p1,
                                   const ml::CVec3& p2, const ml::CVec3& p3, float t) {
    // Hermite segment p1..p2 with the Catmull-Rom tangents (p[i+1] - p[i-1]) / 2.
    float t2 = t * t;
    float t3 = t2 * t;
    float b00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    float b01 = -2.0f * t3 + 3.0f * t2;
    float b10 = t3 - 2.0f * t2 + t;
    float b11 = t3 - t2;
    ml::CVec3 m1;
    ml::CVec3 m2;
    m1 = (p2 - p0) * 0.5f;
    m2 = (p3 - p1) * 0.5f;
    *out = p1 * b00 + m1 * b10 + m2 * b11 + p2 * b01;
}

void VecMath_BuildFacingMatrix(ml::CMat34* out, const ml::CVec3* src, const ml::CVec3* trans) {
    // Build a facing matrix whose Z axis is the (normalized) src direction:
    // X/Y bases are derived from cross products with a reference direction.
    ml::CVec3 xAxis;
    ml::CVec3 axis;
    ml::CVec3 norm;
    ml::CVec3 copyA;
    ml::CVec3 copyB;
    ml::CVec3 copyC;
    ml::CVec3 copyD;
    norm.set(*src);
    bool result = false;
    bool temp = false;
    if (ml::math::abs(norm.x) <= ml::epsilon && ml::math::abs(norm.y) <= ml::epsilon) {
        temp = true;
    }
    if (temp && ml::math::abs(norm.z) <= ml::epsilon) {
        result = true;
    }
    if (!result) {
        if (norm.x * norm.x + norm.y * norm.y + norm.z * norm.z == 0.0f) {
            norm = ml::CVec3::zero;
        } else {
            PSVECNormalize(norm, norm);
        }
    }

    static ml::CVec3 up(0.0f, 1.0f, 0.0f);
    static ml::CVec3 diagonal(1.0f, 0.0f, 1.0f);

    if (ml::math::abs(1.0f - ml::math::abs(norm.y)) <= ml::epsilon) {
        // Near-vertical direction: derive from (1, 0, 1).
        ml::CVec3::cross(copyA, norm, diagonal);
        axis = copyA;
        ml::CVec3::cross(copyB, axis, norm);
        xAxis = copyB;
    } else {
        // Use world up (0, 1, 0).
        ml::CVec3::cross(copyC, up, norm);
        xAxis = copyC;
        ml::CVec3::cross(copyD, norm, xAxis);
        axis = copyD;
    }

    out->m[0][0] = xAxis.x;
    out->m[1][0] = xAxis.y;
    out->m[2][0] = xAxis.z;
    out->m[0][1] = axis.x;
    out->m[1][1] = axis.y;
    out->m[2][1] = axis.z;
    out->m[0][2] = norm.x;
    out->m[1][2] = norm.y;
    out->m[2][2] = norm.z;
    out->m[0][3] = trans->x;
    out->m[1][3] = trans->y;
    out->m[2][3] = trans->z;
}

float VecMath_ClosestPtSeg(const ml::CVec3& a, const ml::CVec3& b,
                               const ml::CVec3& c, float* outT, ml::CVec3* out) {
    // Closest point on segment ab to c: writes the point and its parameter,
    // returns the squared distance.
    ml::CVec3 ab = b - a;
    ml::CVec3 ac = c - a;
    ml::CVec3 bc = c - b;
    float dot = nw4r::math::VEC3Dot(ac, ab);
    if (dot <= 0.0f) {
        *out = a;
        *outT = 0.0f;
        return nw4r::math::VEC3Dot(ac, ac);
    }
    float lenSq = nw4r::math::VEC3Dot(ab, ab);
    if (dot >= lenSq) {
        *out = b;
        *outT = 1.0f;
        return nw4r::math::VEC3Dot(bc, bc);
    }
    *outT = dot / lenSq;
    *out = ab * *outT + a;
    return nw4r::math::VEC3Dot(ac, ac) - dot * *outT;
}

bool VecMath_IsNearSegXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float r2) {
    // Whether c lies beside the segment ab (not past either end) and within the
    // squared distance r2 of it, on the XZ plane.
    ml::CVec3 fa;
    ml::CVec3 fb;
    ml::CVec3 fc;
    fa.x = a.x;
    fa.y = 0.0f;
    fa.z = a.z;
    fb.x = b.x;
    fb.y = 0.0f;
    fb.z = b.z;
    fc.x = c.x;
    fc.y = 0.0f;
    fc.z = c.z;
    ml::CVec3 ab = fb - fa;
    ml::CVec3 ac = fc - fa;
    ml::CVec3 bc = fc - fb;
    float dot = nw4r::math::VEC3Dot(ac, ab);
    if (dot < 0.0f) return false;
    float len2 = nw4r::math::VEC3Dot(ab, ab);
    if (dot > len2) return false;
    float t = dot / len2;
    return nw4r::math::VEC3Dot(ac, ac) - dot * t <= r2;
}

float VecMath_SegmentParam(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c) {
    // Project c onto the line ab: t = dot(a->b, a->c) / |ab|^2, guarded when
    // |ab|^2 is tiny, then clamped to [0, 1].
    ml::CVec3 ab = b - a;
    ml::CVec3 ac = c - a;
    float len2 = nw4r::math::VEC3Dot(ab, ab);
    float dot = nw4r::math::VEC3Dot(ac, ab);
    float t;
    if (len2 < 1e-06f) {
        t = 0.0f;
    } else {
        t = dot / len2;
    }
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t;
}

int VecMath_SegSphereProbe(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out,
                  float radius) {
    // Segment-vs-sphere probe: raise the object position's Y by each of three
    // table offsets (1.0/1.7/0.1) and test the closest point on segment ab
    // against the sphere radius; on a hit push the closest point out to the
    // sphere surface and write it to out. Returns whether any offset hit.
    static float heights[] = {1.0f, 1.7f, 0.1f};
    ml::CVec3 d = *obj->CfObject_getPosVector();
    ml::CVec3 closest;
    float t;
    if (out != 0) *out = d;
    float R = 0.25f + radius;
    float R2 = R * R;
    float baseY = d.y;
    bool cond = false;
    for (u32 i = 0; i < 3; i++) {
        d.y = baseY + heights[i];
        float dist2 = VecMath_ClosestPtSeg(a, b, d, &t, &closest);
        cond = dist2 <= R2;
        if (cond) break;
    }
    if (cond && out != 0) {
        ml::CVec3 dir = d - closest;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->CfObject_getPosVector() - obj->mSubObj54.mPos;
            dir = back - closest;
            if (dir.isZero()) return 1;
        }
        dir.normalizeSub();
        float dist = 0.25f + radius;
        d.x = dir.x * dist;
        d.z = dir.z * dist;
        d.y = obj->CfObject_getPosVector()->y - closest.y;
        *out = d + closest;
    }
    return cond;
}

int VecMath_CircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, float r1, float r2) {
    // Circle-vs-circle overlap test on the XZ plane: true when the squared
    // distance between the two XZ-projected centers is within (r1+r2)^2.
    ml::CVec3 d = *sub - *v;
    d.y = 0.0f;
    float r = r1 + r2;
    return d.lenSq() <= r * r;
}

// Squared distance between two points.
static inline float distSq(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 d = a - b;
    return nw4r::math::VEC3Dot(d, d);
}

// Whether two spheres overlap (VecMath_CircleOverlapXZ in three dimensions).
static inline bool sphereOverlap(const ml::CVec3* a, const ml::CVec3* b, float r1, float r2) {
    ml::CVec3 d = *a - *b;
    float r = r1 + r2;
    return nw4r::math::VEC3Dot(d, d) <= r * r;
}

int VecMath_PushOutCircleXZ(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out) {
    // Whether point is within the object's radius (centre raised by 1), on the XZ plane. When
    // it is and out is given, out is the point pushed out to the boundary.
    ml::CVec3 d = *obj->CfObject_getPosVector();
    if (out != 0) *out = d;
    d.y += 1.0f;
    int cond = VecMath_CircleOverlapXZ(&d, &point, 0.25f, radius);
    if (cond && out != 0) {
        ml::CVec3 dir = d - point;
        dir.y = 0.0f;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->CfObject_getPosVector() - obj->mSubObj54.mPos;
            dir = back - point;
            dir.y = 0.0f;
            if (dir.isZero()) return 1;
        }
        dir.normalizeSub();
        float dist = 0.25f + radius;
        d.x = dir.x * dist;
        d.z = dir.z * dist;
        d.y = obj->CfObject_getPosVector()->y - point.y;
        *out = d + point;
    }
    return cond;
}

bool VecMath_PushApartCircles(const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out, float r1, float r2) {
    // Whether two circles overlap. When they do and out is given, out is a pushed
    // to the far side of b along the centre-to-centre direction.
    if (out != 0) *out = a;
    bool overlap = sphereOverlap(&b, &a, r2, r1);
    if (overlap) {
        if (out != 0) {
            ml::CVec3 dir = a - b;
            if (dir.isZero()) {
                // Randomise the direction when the centres coincide.
                ml::MTRand* rand = ml::MTRand::getInstance();
                dir.x = rand->randFloat1() - 0.5f;
                dir.z = rand->randFloat1() - 0.5f;
            }
            if (!dir.isZero()) {
                dir.normalizeSub();
            }
            out->x = dir.x * (r1 + r2) + b.x;
            out->z = dir.z * (r1 + r2) + b.z;
            out->y = a.y;
        }
    }
    return overlap;
}

int VecMath_PushOutSphere(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out) {
    // Whether point is within the object's radius (centre raised by 1). When
    // it is and out is given, out is the point pushed out to the boundary.
    ml::CVec3 d = *obj->CfObject_getPosVector();
    if (out != 0) *out = d;
    d.y += 1.0f;
    int cond = sphereOverlap(&point, &d, radius, 0.25f);
    if (cond && out != 0) {
        ml::CVec3 dir = d - point;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->CfObject_getPosVector() - obj->mSubObj54.mPos;
            dir = back - point;
            if (dir.isZero()) return 1;
        }
        dir.normalizeSub();
        float dist = 0.25f + radius;
        d.x = dir.x * dist;
        d.z = dir.z * dist;
        d.y = obj->CfObject_getPosVector()->y - point.y;
        *out = d + point;
    }
    return cond;
}

int VecMath_PushOutCylinder(cf::CfObject* obj, const ml::CVec3& point, ml::CVec3* out, float radius,
                  float h) {
    // Whether the raised centre (pos + (0,1,0)) is in the cylinder of the given
    // radius and height standing on point. When it is and out is given, out is the
    // point pushed out through the side.
    ml::CVec3 d = *obj->CfObject_getPosVector();
    if (out != 0) *out = d;
    d.y += 1.0f;
    int inHeight;
    int inRadius = VecMath_CircleOverlapXZ(&d, &point, 0.25f, radius);
    float top = point.y + h;
    inHeight = point.y <= d.y && d.y <= top;
    if (inRadius && inHeight && out != 0) {
        if (inRadius) {
            ml::CVec3 dir = d - point;
            dir.y = 0.0f;
            if (dir.isZero()) {
                // Coincident centers: retry from the object's reference point.
                ml::CVec3 back = *obj->CfObject_getPosVector() - obj->mSubObj54.mPos;
                dir = back - point;
                dir.y = 0.0f;
                if (dir.isZero()) return 1;
            }
            dir.normalizeSub();
            float dist = 0.25f + radius;
            d.x = dir.x * dist;
            d.z = dir.z * dist;
            d.y = obj->CfObject_getPosVector()->y - point.y;
        }
        *out = d + point;
    }
    return inRadius && inHeight;
}

void VecMath_ClampVecAABB(const ml::CVec3* src, const ml::CVec3* min, const ml::CVec3* max, ml::CVec3* dst) {
    // Clamp a copy of src component-wise into the [min, max] AABB.
    *dst = *src;
    if (dst->x < min->x) {
        dst->x = min->x;
    } else if (dst->x > max->x) {
        dst->x = max->x;
    }
    if (dst->y < min->y) {
        dst->y = min->y;
    } else if (dst->y > max->y) {
        dst->y = max->y;
    }
    if (dst->z < min->z) {
        dst->z = min->z;
    } else if (dst->z > max->z) {
        dst->z = max->z;
    }
}

// name-guess: the point moved onto the plane along the normal. Here mDist is the
// distance of the plane from the origin, dot(normal, point on it).
static inline ml::CVec3 projectOnPlane(const ml::CPlane& plane, const ml::CVec3& point) {
    float dist = nw4r::math::VEC3Dot(plane.mNormal, point) - plane.mDist;
    return point - plane.mNormal * dist;
}

int VecMath_PushOutBoxMtx(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, const ml::CMat34* mat,
                  ml::CVec3* out) {
    // Whether the raised centre (pos + (0,1,0), transformed by mat when given) is in
    // the box [a - 0.5, b + 0.5]. When it is and out is given, out is the centre
    // projected onto the face the object's reference direction leaves through, at
    // the object's height.
    ml::CVec3 clamped;
    ml::CVec3 d = *obj->CfObject_getPosVector();
    if (out != 0) *out = d;
    ml::CVec3 min;
    ml::CVec3 max;
    min.x = a.x - 0.5f;
    min.y = a.y - 0.5f;
    min.z = a.z - 0.5f;
    max.x = b.x + 0.5f;
    max.y = b.y + 0.5f;
    max.z = b.z + 0.5f;
    d.y += 1.0f;
    if (mat != 0) {
        d = *mat * d;
    }
    float R = 0.0f;
    VecMath_ClampVecAABB(&d, &min, &max, &clamped);
    // Inside the box iff the clamp left d unchanged.
    bool cond = distSq(clamped, d) <= R * R;
    if (cond && out != 0) {
        // The face the reference direction leaves through.
        ml::CVec3 normal;
        ml::CVec3 corner;
        ml::CVec3 dir = *obj->CfObject_getPosVector() - obj->mSubObj54.mPos;
        if (dir.z <= min.z) {
            normal = ml::CVec3(0.0f, 0.0f, -1.0f);
            corner = min;
        } else if (dir.z >= max.z) {
            normal = ml::CVec3(0.0f, 0.0f, 1.0f);
            corner = max;
        } else if (dir.x <= min.x) {
            normal = ml::CVec3(-1.0f, 0.0f, 0.0f);
            corner = min;
        } else if (dir.x >= max.x) {
            normal = ml::CVec3(1.0f, 0.0f, 0.0f);
            corner = max;
        } else {
            return cond;
        }
        ml::CPlane plane;
        plane.mNormal = normal;
        plane.mDist = nw4r::math::VEC3Dot(normal, corner);
        *out = projectOnPlane(plane, clamped);
        out->y = obj->CfObject_getPosVector()->y;
    }
    return cond;
}

void cf::CfDebugDrawManager::renderSphere(const ml::CVec3* center, float radius) {
    CDrawGX draw;
    TexMan_ApplyCamPersp_034C(gmScene, &draw, gmCurrentView);

    // Inline temporary: the setCol argument setup interleaves between the
    // constant loads exactly like retail.
    draw.setCol(ml::CCol4(0.0f, 1.0f, 1.0f, 0.3f));

    // Position floats read into locals so the constant stores schedule first;
    // retail fetches E8/D8 before the three position loads.
    float pz = center->z;
    float py = center->y;
    float px = center->x;
    ml::CMat34 mat(
        1.0f, 0.0f, 0.0f, px,
        0.0f, 1.0f, 0.0f, py,
        0.0f, 0.0f, 1.0f, pz);
    draw.setMatrix(mat);

    // Two nested loops of triangle-strip vertices (8x9 grid on the sphere).
    draw.begin(6, 0x90);
    // Sphere grid: two stacked rings (i, i+1) x 9 segment vertices; every
    // angle is recomputed naively as (2*pi*n)/8 in double, then converted to
    // FIdx degrees for the trig kernels - retail does no CSE here.
    double twoPi = 2.0 * ml::pi;
    // Segment count as a variable: MWCC const-propagates the value (li 8)
    // but keeps the int->double conversion intrinsic runtime-expanded, which
    // is exactly what retail emits per angle.
    int seg = 8;
    for (int i = 0; i < 8; i++) {
        float rs1 = radius * nw4r::math::SinFIdx(40.743664f * (float)(twoPi * (double)i / seg));
        float rc1 = radius * nw4r::math::CosFIdx(40.743664f * (float)(twoPi * (double)i / seg));
        float rs2 = radius * nw4r::math::SinFIdx(40.743664f * (float)(twoPi * (double)(i + 1) / seg));
        float rc2 = radius * nw4r::math::CosFIdx(40.743664f * (float)(twoPi * (double)(i + 1) / seg));
        for (int j = 0; j <= 8; j++) {
            float s3 = nw4r::math::SinFIdx(40.743664f * (float)(twoPi * (double)j / seg));
            float c3 = nw4r::math::CosFIdx(40.743664f * (float)(twoPi * (double)j / seg));
            // Multiply order mirrors retail: y1, x1, x2, y2.
            float x1 = rc1 * c3;
            float y1 = rc1 * s3;
            float x2 = rc2 * c3;
            float y2 = rc2 * s3;
            draw.add(ml::CVec3(x1, y1, rs1));
            draw.add(ml::CVec3(x2, y2, rs2));
        }
    }
    draw.end();
}

// Shared cylinder/capsule debug-draw body: start in r3, the axis end point in
// r4, the draw color in r5, the capsule flag in r6 and the radius in f1.
//
// Twelve transformed-point buffers are declared at function scope: MWCC gives
// each draw.add site its own stack slot (retail frame layout), so they must
// never be merged into block-scoped temporaries.
void cf::CfDebugDrawManager::renderCylinder(const ml::CVec3* start, const ml::CVec3* endPt,
                                            const ml::CCol4* col, bool mode, float radius) {
    // Axis direction: end - start via operator- (inlined VEC3Sub paired-single
    // kernel into a temp, then component copy into dir).
    ml::CVec3 dir = *endPt - *start;
    float len = PSVECMag(dir);

    // Facing matrix along the axis, translated to the cylinder base.
    ml::CMat34 mat;
    VecMath_BuildFacingMatrix(&mat, &dir, start);

    if (mode == false) {
        radius *= 0.77f;
    }

    CDrawGX draw;
    TexMan_ApplyCamPersp_034C(gmScene, &draw, gmCurrentView);
    draw.setCol(*col);

    // Cylinder wall drawn as two 18-vertex triangle strips. Every angle is
    // recomputed naively in double exactly like retail - no CSE between the
    // CosFIdx/SinFIdx calls.
    int seg = 8;
    draw.begin(6, 0x12);
    for (int i = 0; i <= seg; i++) {
        float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
        float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
        draw.add(mat * ml::CVec3(c, s, 0.0f));
        draw.add(mat * ml::CVec3(c, s, len));
    }
    draw.end();
    draw.begin(6, 0x12);
    for (int i = 0; i <= seg; i++) {
        float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
        float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
        draw.add(mat * ml::CVec3(c, s, len));
        draw.add(mat * ml::CVec3(c, s, 0.0f));
    }
    draw.end();

    if (mode != false) {
        // Capsule: negative hemisphere cap center then its rim ring.
        draw.begin(7, 0xa);
        draw.add(mat * ml::CVec3(0.0f, 0.0f, -radius));
        for (int i = 0; i <= seg; i++) {
            float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
            float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
            draw.add(mat * ml::CVec3(c, s, 0.0f));
        }
        draw.end();

        // Positive cap: apex at len+radius, rim ring walked with descending
        // angles (seg - i) like retail.
        draw.begin(7, 0xa);
        draw.add(mat * ml::CVec3(0.0f, 0.0f, len + radius));
        for (int i = 0; i <= seg; i++) {
            float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)(seg - i) / seg));
            float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)(seg - i) / seg));
            draw.add(mat * ml::CVec3(c, s, len));
        }
        draw.end();
    } else {
        // Plain cylinder caps: flat disc center + rim ring at each end.
        draw.begin(7, 0xa);
        draw.add(mat * ml::CVec3(0.0f, 0.0f, 0.0f));
        for (int i = 0; i <= seg; i++) {
            float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
            float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)i / seg));
            draw.add(mat * ml::CVec3(c, s, 0.0f));
        }
        draw.end();

        draw.begin(7, 0xa);
        draw.add(mat * ml::CVec3(0.0f, 0.0f, len));
        for (int i = 0; i <= seg; i++) {
            float c = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (double)(seg - i) / seg));
            float s = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (double)(seg - i) / seg));
            draw.add(mat * ml::CVec3(c, s, len));
        }
        draw.end();
    }
}

// Copy pos to out, 1.5 higher: the point the ground probes start from.
static inline void raisePoint(ml::CVec3* out, const ml::CVec3* pos) {
    *out = *pos;
    out->y += 1.5f;
}

// Probe the map straight up or down from a point. On a hit, returns nonzero and gives
// the hit point and its normal.
static inline int probeGround(const ml::CVec3* from, ml::CVec3* point, ml::CVec3* normal, int filter,
                              float length, float f2) {
    int hit = ScnRes_VertRayForward_E398(from, length, f2, filter, 0, 0);
    if (hit != 0) {
        ScnRes_CopyEntryHead(point, 0);
        ScnRes_CopyEntryMid(normal, 0);
    }
    return hit;
}

int VecMath_GroundProbeDown(const ml::CVec3* a, ml::CVec3* b, int filter, float f, float g) {
    // Raise the point by 1.5 and drop it onto the ground, or onto the collision
    // object standing on it when that one is hit first.
    raisePoint(b, a);
    ml::CVec3 normal;
    ml::CVec3 ground(0.0f, -1e+05f, 0.0f);
    int hit = probeGround(b, &ground, &normal, filter, -f, g);
    int ret = 1;
    if (hit != 0) {
        ml::CVec3 top;
        ml::CVec3 end = *b + ml::CVec3(0.0f, -f, 0.0f);
        if (ColiQuerySegment(sEneColiProbe, b, &end, 1, 0) != 0) {
            top.set(sEneColiProbe->mHitPos);
            if (ml::CVec3::distSq(*b, top) < ml::CVec3::distSq(*b, ground)) {
                b->y = 0.2f + top.y;
            } else {
                b->y = ground.y;
            }
            ret = 0;
        } else {
            b->y = ground.y;
        }
    } else {
        b->y = a->y;
        ret = 0;
    }
    return ret;
}

int VecMath_GroundProbeDual(const ml::CVec3* pos, ml::CVec3* out, s32 flags, float f1, float f2) {
    // Two-way variant of VecMath_GroundProbeDown: probe upward and downward and
    // use the nearer ground height.
    raisePoint(out, pos);
    ml::CVec3 normal;
    ml::CVec3 above(0.0f, 1e+05f, 0.0f);
    ml::CVec3 ground(0.0f, -1e+05f, 0.0f);
    int hitUp = probeGround(out, &above, &normal, flags, f1, f2);
    int hitDown = probeGround(out, &ground, &normal, flags, -f1, f2);
    float distUp = ml::math::abs(above.y - pos->y);
    float distDown = ml::math::abs(ground.y - pos->y);
    if (distUp < distDown && hitUp != 0) {
        ground = above;
    }
    int ret = 1;
    if (hitDown != 0 || hitUp != 0) {
        ml::CVec3 top;
        ml::CVec3 end = *out + ml::CVec3(0.0f, -f1, 0.0f);
        if (ColiQuerySegment(sEneColiProbe, out, &end, 1, 0) != 0) {
            top.set(sEneColiProbe->mHitPos);
            if (ml::CVec3::distSq(*out, top) < ml::CVec3::distSq(*out, ground)) {
                out->y = 0.2f + top.y;
            } else {
                out->y = ground.y;
            }
            ret = 0;
        } else {
            out->y = ground.y;
        }
    } else {
        out->y = pos->y;
        ret = 0;
    }
    return ret;
}


void cf::CfDebugDrawManager::renderCylinder(const ml::CVec3* start, const ml::CVec3* end,
                                            const ml::CCol4* col, float radius) {
    renderCylinder(start, end, col, false, radius);
}
void cf::CfDebugDrawManager::renderCapsule(const ml::CVec3* start, const ml::CVec3* end,
                                           const ml::CCol4* col, float radius) {
    renderCylinder(start, end, col, true, radius);
}
