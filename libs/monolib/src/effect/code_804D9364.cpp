// Emission-vector generators: a random point in a cone, box, cylinder or arc.
//
// `scale` holds the shape's size, `dir` the owner's scale. `radius` is the hollow inner
// part as a fraction of the size: 0 uses the whole volume, 1 only the surface.

#include <harness_catalog.h>
#include <nw4r/math.h>
#include <monolib/math.hpp>
#include <monolib/effect/CERand.hpp>
#include <monolib/effect/code_804DD754.hpp>

// Sine and cosine from the one-degree tables, interpolated.
static inline f32 sinTbl(f32 rad) {
    f32 deg = rad * 57.29578f;
    s32 whole = (s32)deg;
    s32 index = whole % 360;
    f32 frac = deg - whole;
    if (index < 0) index += 360;
    return frac * sGradSinTable[index].delta + sGradSinTable[index].value;
}

static inline f32 cosTbl(f32 rad) {
    f32 deg = rad * 57.29578f;
    s32 whole = (s32)deg;
    s32 index = whole % 360;
    f32 frac = deg - whole;
    if (index < 0) index += 360;
    return frac * sCosTable[index].delta + sCosTable[index].value;
}

extern "C" {

// Random direction from the angle ranges scale->y (around Y) and scale->z (from Y), in
// degrees; 0 means the full range.
void cerandRandDir(ml::CVec3* out, const ml::CVec3* scale, const ml::CVec3* dir, f32 radius) {
    ml::CVec3 size(scale->x * dir->x, scale->y, scale->z);
    f32 minLen = size.x * radius;

    f32 len = nw4r::math::FSqrt(size.x * (size.x * ceRandomizer.randF()));
    if (0.0f < radius && radius < 1.0f) {
        while (len < minLen) {
            len = nw4r::math::FSqrt(size.x * (size.x * ceRandomizer.randF()));
        }
    } else if (radius >= 1.0f) {
        len = size.x;
    }

    int yawRange = (int)-size.y;
    if (yawRange == 0) {
        yawRange = 360;
    }
    f32 yaw = ml::math::degToRad(yawRange * ceRandomizer.randF());
    out->x = cosTbl(yaw);
    out->y = 0.0f;
    out->z = sinTbl(yaw);
    out->normalizeSub();

    int pitchRange = (int)size.z;
    if (pitchRange == 0) {
        pitchRange = 180;
    }
    f32 pitch = ml::math::degToRad(pitchRange * ceRandomizer.randF());
    out->x *= sinTbl(pitch);
    out->y = cosTbl(pitch);

    f32 roll = ml::math::degToRad(pitchRange * ceRandomizer.randF());
    out->y *= cosTbl(roll);
    out->z *= sinTbl(roll);
    out->normalizeSub();

    *out = *out * len;
}

// Random point in a box.
void cerandRandBox(ml::CVec3* out, const ml::CVec3* scale, const ml::CVec3* dir, f32 radius) {
    ml::CVec3 size;
    size.x = scale->x * dir->x;
    size.y = scale->y * dir->y;
    size.z = scale->z * dir->z;

    CERand::randVec(out);
    if (0.0f < radius && radius < 1.0f) {
        radius *= 0.5f;
        while (ml::math::abs(out->x) < radius &&
               ml::math::abs(out->y) < radius &&
               ml::math::abs(out->z) < radius) {
            CERand::randVec(out);
        }
    } else if (radius >= 1.0f) {
        f32 side = 0.5f * ceRandomizer.randSign();
        out->v[ml::math::mtRand(3)] = side;
    }

    out->x *= size.x;
    out->y *= size.y;
    out->z *= size.z;
}

// Random point in a cylinder sector of -scale->z degrees; 0 means the full circle.
void cerandRandCylinder(ml::CVec3* out, const ml::CVec3* scale, const ml::CVec3* dir, f32 radius) {
    ml::CVec3 size(scale->x * dir->x, scale->y * dir->y, scale->z);

    int range = (int)-size.z;
    if (range == 0) {
        range = 360;
    }
    f32 angle = ml::math::degToRad(range * ceRandomizer.randF());
    f32 minLen = size.x * radius;

    f32 len = nw4r::math::FSqrt(size.x * (size.x * ceRandomizer.randF()));
    if (0.0f < radius && radius < 1.0f) {
        while (len < minLen) {
            len = nw4r::math::FSqrt(size.x * (size.x * ceRandomizer.randF()));
        }
    } else if (1.0f <= radius) {
        len = size.x;
    }

    out->x = len * cosTbl(angle);
    out->y = size.y * ceRandomizer.randFHalf();
    out->z = len * sinTbl(angle);
}

// Random point on an arc of -scale->y degrees in the X/Z plane; 0 means the full circle.
void cerandRandArc(ml::CVec3* out, const ml::CVec3* scale, const ml::CVec3* dir) {
    ml::CVec3 size(scale->x * dir->x, scale->y, 0.0f);

    int range = (int)-size.y;
    if (range == 0) {
        range = 360;
    }
    f32 angle = DEG2RAD(range * ceRandomizer.randF());

    out->x = size.x * cosTbl(angle);
    out->y = 0.0f;
    out->z = size.x * sinTbl(angle);
}

} // extern "C"
