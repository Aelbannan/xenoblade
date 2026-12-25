
#include "monolib/scn/ScnColi.hpp"
#include "kyoshin/harness_catalog.hpp"
#include "kyoshin/code_800A3B24.hpp"
#include "kyoshin/cf/CfDebugDrawManager.hpp"
#include "monolib/math/CVec3.hpp"
#include "monolib/math/MTRand.hpp"
#include "monolib/core/CDrawGX.hpp"
#include "monolib/scn/CScnTexWorkMan.hpp"
#include "kyoshin/cf/CfGameManagerData.hpp"
#include "monolib/math/FloatUtils.hpp"
#include "kyoshin/cf/object/CfObject.hpp"
#include "kyoshin/cf/object/CfObjectMove.hpp"
#include "monolib/coli/ColiShape.hpp"

class CScn;
class CView;

ml::CVec3 randomAngleOffset(int seed) {
    // Quarter turns, taken in rotation so that successive points spread around the circle.
    static u8 quarter;
    static float offsets[4] = {0.0f, ml::pi, ml::halfpi, 3.0f * ml::halfpi};
    ml::MTRand* rand = ml::MTRand::getInstance();
    // A random angle up to a quarter turn, plus one of the four offsets.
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

ml::CVec3* normalizeInPlace(ml::CVec3* v) {
    // Normalize v in place and return it; a (near-)zero v is left as it is.
    if (!v->isZero()) {
        v->normalizeSub();
    }
    return v;
}

float normalizeReturnLength(ml::CVec3* v) {
    // Normalize v in place; returns the magnitude (0.0f if v is (near-)zero).
    float mag = 0.0f;
    if (!v->isZero()) {
        mag = v->length();
        nw4r::math::VEC3Scale(*v, *v, 1.0f / mag);
    }
    return mag;
}

float lengthXZ(const ml::CVec3& v) {
    // XZ-plane length (0 for (near-)zero vectors).
    float len = 0.0f;
    if (!v.isZero()) {
        len = v.getLengthXZ();
    }
    return len;
}

float safeSqrtF(float x) {
    // 0 for numbers near zero.
    if (ml::math::abs(x) > ml::epsilon) {
        return nw4r::math::FSqrt(x);
    }
    return 0.0f;
}

void wrapAnglesPi(ml::CVec3* v) {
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

bool isTurnLeftXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c) {
    // True when the Y component of (b-a) x (c-a) is positive.
    ml::CVec3 ab = b - a;
    ml::CVec3 ac = c - a;
    return ab.z * ac.x - ab.x * ac.z > 0.0f;
}

void lerpVec(ml::CVec3* out, const ml::CVec3& a, const ml::CVec3& b, float t) {
    // Linear interpolation: out = a + (b - a) * t.
    ml::CVec3 res = a + (b - a) * t;
    *out = res;
}

void catmullRom(ml::CVec3* out, const ml::CVec3& p0, const ml::CVec3& p1,
                                   const ml::CVec3& p2, const ml::CVec3& p3, float t) {
    // Hermite segment p1..p2 with the Catmull-Rom tangents (p[i+1] - p[i-1]) / 2.
    float t2 = t * t;
    float t3 = t2 * t;
    float b00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    float b01 = -2.0f * t3 + 3.0f * t2;
    float b10 = t3 - 2.0f * t2 + t;
    float b11 = t3 - t2;
    ml::CVec3 tangent1;
    ml::CVec3 tangent2;
    tangent1 = 0.5f * (p2 - p0);
    tangent2 = 0.5f * (p3 - p1);
    *out = b00 * p1 + b10 * tangent1 + b11 * tangent2 + b01 * p2;
}

void buildFacingMatrix(ml::CMat34* out, const ml::CVec3* src, const ml::CVec3* trans) {
    // A matrix whose Z axis points along `src`.
    ml::CVec3 xAxis;
    ml::CVec3 axis;
    ml::CVec3 norm;
    norm.set(*src);
    bool result = false;
    bool isXyZero = false;
    if (ml::math::abs(norm.x) <= ml::epsilon && ml::math::abs(norm.y) <= ml::epsilon) {
        isXyZero = true;
    }
    if (isXyZero && ml::math::abs(norm.z) <= ml::epsilon) {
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
        ml::CVec3 copyA;
        // Near-vertical direction: derive from (1, 0, 1).
        ml::CVec3::cross(copyA, norm, diagonal);
        axis = copyA;
        ml::CVec3 copyB;
        ml::CVec3::cross(copyB, axis, norm);
        xAxis = copyB;
    } else {
        ml::CVec3 copyC;
        // Use world up (0, 1, 0).
        ml::CVec3::cross(copyC, up, norm);
        xAxis = copyC;
        ml::CVec3 copyD;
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

float closestPointOnSegment(const ml::CVec3& a, const ml::CVec3& b,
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

bool isNearSegmentXZ(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c, float radiusSq) {
    // Whether c lies beside the segment ab (not past either end) and within the
    // squared distance radiusSq of it, on the XZ plane.
    ml::CVec3 fa;
    fa.x = a.x;
    fa.y = 0.0f;
    fa.z = a.z;
    ml::CVec3 fb;
    fb.x = b.x;
    fb.y = 0.0f;
    fb.z = b.z;
    ml::CVec3 fc;
    fc.x = c.x;
    fc.y = 0.0f;
    fc.z = c.z;
    ml::CVec3 ab = fb - fa;
    ml::CVec3 ac = fc - fa;
    ml::CVec3 bc = fc - fb; // not used, but retail works it out
    float dot = nw4r::math::VEC3Dot(ac, ab);
    if (dot < 0.0f) return false;
    float len2 = nw4r::math::VEC3Dot(ab, ab);
    if (dot > len2) return false;
    float t = dot / len2;
    return nw4r::math::VEC3Dot(ac, ac) - dot * t <= radiusSq;
}

float getSegmentParam(const ml::CVec3& a, const ml::CVec3& b, const ml::CVec3& c) {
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

int probeSegmentSphere(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out,
                  float radius) {
    // Tests the segment ab against a sphere at three heights of the object. On a hit the nearest point is pushed out of
    // the sphere.
    static float heights[] = {1.0f, 1.7f, 0.1f};
    ml::CVec3 d = *obj->getPosVector();
    if (out != nullptr) *out = d;
    float R = 0.25f + radius;
    float R2 = R * R;
    float baseY = d.y;
    bool cond = false;
    ml::CVec3 closest;
    for (u32 i = 0; i < 3; i++) {
        d.y = baseY + heights[i];
        float t;
        float dist2 = closestPointOnSegment(a, b, d, &t, &closest);
        cond = dist2 <= R2;
        if (cond) break;
    }
    if (cond && out != nullptr) {
        ml::CVec3 dir = d - closest;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->getPosVector() - obj->mMoveDelta;
            dir = back - closest;
            if (dir.isZero()) return 1;
        }
        dir.normalizeSub();
        float dist = 0.25f + radius;
        d.x = dir.x * dist;
        d.z = dir.z * dist;
        d.y = obj->getPosVector()->y - closest.y;
        *out = d + closest;
    }
    return cond;
}

int isCircleOverlapXZ(const ml::CVec3* sub, const ml::CVec3* v, float radiusA, float radiusB) {
    // Circle-vs-circle overlap test on the XZ plane: true when the squared
    // distance between the two XZ-projected centers is within (radiusA+radiusB)^2.
    ml::CVec3 d = *sub - *v;
    d.y = 0.0f;
    float r = radiusA + radiusB;
    return d.lenSq() <= r * r;
}

// Squared distance between two points.
static inline float distSq(const ml::CVec3& a, const ml::CVec3& b) {
    ml::CVec3 d = a - b;
    return nw4r::math::VEC3Dot(d, d);
}

// Whether two spheres overlap (isCircleOverlapXZ in three dimensions).
static inline bool sphereOverlap(const ml::CVec3* a, const ml::CVec3* b, float radiusA, float radiusB) {
    ml::CVec3 d = *a - *b;
    float r = radiusA + radiusB;
    return nw4r::math::VEC3Dot(d, d) <= r * r;
}

// name-guess: offset from point to the edge of the circle in this direction, at the height of the object.
static inline void setPushOffset(cf::CfObject* obj, const ml::CVec3& point, ml::CVec3& dir, float radius, ml::CVec3& d) {
    dir.normalizeSub();
    float dist = 0.25f + radius;
    d.x = dir.x * dist;
    d.z = dir.z * dist;
    d.y = obj->getPosVector()->y - point.y;
}

int pushOutCircleXZ(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out) {
    // Whether point is within the object's radius (centre raised by 1), on the XZ plane. When
    // it is and out is given, out is the point pushed out to the boundary.
    ml::CVec3 d = *obj->getPosVector();
    if (out != nullptr) *out = d;
    d.y += 1.0f;
    int cond = isCircleOverlapXZ(&d, &point, 0.25f, radius);
    if (cond && out != nullptr) {
        ml::CVec3 dir = d - point;
        dir.y = 0.0f;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->getPosVector() - obj->mMoveDelta;
            dir = back - point;
            dir.y = 0.0f;
            if (dir.isZero()) return 1;
        }
        setPushOffset(obj, point, dir, radius, d);
        *out = d + point;
    }
    return cond;
}

bool pushApartCircles(const ml::CVec3& a, const ml::CVec3& b, ml::CVec3* out, float radiusA, float radiusB) {
    // Whether two circles overlap. When they do and out is given, out is a pushed
    // to the far side of b along the centre-to-centre direction.
    if (out != nullptr) *out = a;
    bool overlap = sphereOverlap(&b, &a, radiusB, radiusA);
    if (overlap) {
        if (out != nullptr) {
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
            out->x = dir.x * (radiusA + radiusB) + b.x;
            out->z = dir.z * (radiusA + radiusB) + b.z;
            out->y = a.y;
        }
    }
    return overlap;
}

int pushOutSphere(cf::CfObject* obj, const ml::CVec3& point, float radius, ml::CVec3* out) {
    // Whether point is within the object's radius (centre raised by 1). When
    // it is and out is given, out is the point pushed out to the boundary.
    ml::CVec3 d = *obj->getPosVector();
    if (out != nullptr) *out = d;
    d.y += 1.0f;
    int cond = sphereOverlap(&point, &d, radius, 0.25f);
    if (cond && out != nullptr) {
        ml::CVec3 dir = d - point;
        if (dir.isZero()) {
            // Coincident centers: retry from the object's reference point.
            ml::CVec3 back = *obj->getPosVector() - obj->mMoveDelta;
            dir = back - point;
            if (dir.isZero()) return 1;
        }
        setPushOffset(obj, point, dir, radius, d);
        *out = d + point;
    }
    return cond;
}

int pushOutCylinder(cf::CfObject* obj, const ml::CVec3& point, ml::CVec3* out, float radius,
                  float h) {
    // Whether the raised centre (pos + (0,1,0)) is in the cylinder of the given
    // radius and height standing on point. When it is and out is given, out is the
    // point pushed out through the side.
    ml::CVec3 d = *obj->getPosVector();
    if (out != nullptr) *out = d;
    d.y += 1.0f;
    int inRadius = isCircleOverlapXZ(&d, &point, 0.25f, radius);
    float top = point.y + h;
    int inHeight = point.y <= d.y && d.y <= top;
    if (inRadius && inHeight && out != nullptr) {
        if (inRadius) {
            ml::CVec3 dir = d - point;
            dir.y = 0.0f;
            if (dir.isZero()) {
                // Coincident centers: retry from the object's reference point.
                ml::CVec3 back = *obj->getPosVector() - obj->mMoveDelta;
                dir = back - point;
                dir.y = 0.0f;
                if (dir.isZero()) return 1;
            }
            setPushOffset(obj, point, dir, radius, d);
        }
        *out = d + point;
    }
    return inRadius && inHeight;
}

void clampVecAABB(const ml::CVec3* src, const ml::CVec3* min, const ml::CVec3* max, ml::CVec3* dst) {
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

int pushOutBoxMtx(cf::CfObject* obj, const ml::CVec3& a, const ml::CVec3& b, const ml::CMat34* mat,
                  ml::CVec3* out) {
    // Whether the raised centre (pos + (0,1,0), transformed by mat when given) is in
    // the box [a - 0.5, b + 0.5]. When it is and out is given, out is the centre
    // projected onto the face the object's reference direction leaves through, at
    // the object's height.
    ml::CVec3 clamped;
    ml::CVec3 d = *obj->getPosVector();
    if (out != nullptr) *out = d;
    ml::CVec3 min(a);
    ml::CVec3 max(b);
    min.x -= 0.5f;
    min.y -= 0.5f;
    min.z -= 0.5f;
    max.x += 0.5f;
    max.y += 0.5f;
    max.z += 0.5f;
    d.y += 1.0f;
    if (mat != nullptr) {
        d = *mat * d;
    }
    float R = 0.0f;
    clampVecAABB(&d, &min, &max, &clamped);
    // Inside the box iff the clamp left d unchanged.
    bool cond = distSq(clamped, d) <= R * R;
    if (cond && out != nullptr) {
        // The face the reference direction leaves through.
        ml::CVec3 normal;
        ml::CVec3 corner;
        ml::CVec3 dir = *obj->getPosVector() - obj->mMoveDelta;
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
        out->y = obj->getPosVector()->y;
    }
    return cond;
}

void cf::CfDebugDrawManager::renderSphere(const ml::CVec3* center, float radius) {
    CDrawGX draw;
    setScenePerspective(gmScene, &draw, gmCurrentView);

    draw.setCol(ml::CCol4(0.0f, 1.0f, 1.0f, 0.3f));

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
    double twoPi = 2.0 * ml::pi;
    int seg = 8;
    for (int i = 0; i < 8; i++) {
        float z1 = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * i / seg));
        float ringRadius1 = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * i / seg));
        float z2 = radius * nw4r::math::SinFIdx(40.743664f * (float)(2.0 * ml::pi * (i + 1) / seg));
        float ringRadius2 = radius * nw4r::math::CosFIdx(40.743664f * (float)(2.0 * ml::pi * (i + 1) / seg));
        for (int j = 0; j <= 8; j++) {
            float sinTurn = nw4r::math::SinFIdx(40.743664f * (float)(twoPi * (double)j / seg));
            float cosTurn = nw4r::math::CosFIdx(40.743664f * (float)(twoPi * (double)j / seg));
            float x1 = ringRadius1 * cosTurn;
            float y1 = ringRadius1 * sinTurn;
            float x2 = ringRadius2 * cosTurn;
            float y2 = ringRadius2 * sinTurn;
            draw.add(ml::CVec3(x1, y1, z1));
            draw.add(ml::CVec3(x2, y2, z2));
        }
    }
    draw.end();
}

// Draws a cylinder, or a capsule with round ends.
void cf::CfDebugDrawManager::renderCylinder(const ml::CVec3* start, const ml::CVec3* endPt,
                                            const ml::CCol4* col, bool mode, float radius) {
    ml::CVec3 dir = *endPt - *start;
    float len = PSVECMag(dir);

    // Facing matrix along the axis, translated to the cylinder base.
    ml::CMat34 mat;
    buildFacingMatrix(&mat, &dir, start);

    if (mode == false) {
        radius *= 0.77f;
    }

    CDrawGX draw;
    setScenePerspective(gmScene, &draw, gmCurrentView);
    draw.setCol(*col);

    // The wall.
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

        // One end.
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
                              float length, float lift) {
    int hit = ScnColi_QueryVertical(from, length, lift, filter, 0, 0);
    if (hit != 0) {
        ScnColi_CopyHitPos(point, 0);
        ScnColi_CopyHitNormal(normal, 0);
    }
    return hit;
}

// name-guess, stripped: a removed third ground probe, whether there is ground above or below.
// Evidence: retail's constants 100000 and -100000 stand before the 1.5 and the 0.2 of the two
// probes below, but probeGroundDown, the first of them, has no 100000. So a function in front of it
// used both, and it did not raise the point. Nothing in the game calls it and the linker dropped it;
// the name, the parameters and the body are guesses, modelled on probeGroundDual.
bool hasGroundNear(const ml::CVec3* pos, s32 flags, float length, float lift) {
    ml::CVec3 normal;
    ml::CVec3 above(0.0f, 1e+05f, 0.0f);
    ml::CVec3 ground(0.0f, -1e+05f, 0.0f);
    int hitUp = probeGround(pos, &above, &normal, flags, length, lift);
    int hitDown = probeGround(pos, &ground, &normal, flags, -length, lift);
    return hitDown != 0 || hitUp != 0;
}

int probeGroundDown(const ml::CVec3* a, ml::CVec3* b, int filter, float f, float g) {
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
        if (sColiManager->querySegment(b, &end, 1, nullptr) != 0) {
            top.set(sColiManager->mHitPos);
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

int probeGroundDual(const ml::CVec3* pos, ml::CVec3* out, s32 flags, float length, float lift) {
    // Two-way variant of probeGroundDown: probe upward and downward and
    // use the nearer ground height.
    raisePoint(out, pos);
    ml::CVec3 normal;
    ml::CVec3 above(0.0f, 1e+05f, 0.0f);
    ml::CVec3 ground(0.0f, -1e+05f, 0.0f);
    int hitUp = probeGround(out, &above, &normal, flags, length, lift);
    int hitDown = probeGround(out, &ground, &normal, flags, -length, lift);
    float distUp = ml::math::abs(above.y - pos->y);
    float distDown = ml::math::abs(ground.y - pos->y);
    if (distUp < distDown && hitUp != 0) {
        ground = above;
    }
    int ret = 1;
    if (hitDown != 0 || hitUp != 0) {
        ml::CVec3 top;
        ml::CVec3 end = *out + ml::CVec3(0.0f, -length, 0.0f);
        if (sColiManager->querySegment(out, &end, 1, nullptr) != 0) {
            top.set(sColiManager->mHitPos);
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
