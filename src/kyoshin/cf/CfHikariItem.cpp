#include "kyoshin/cf/CfHikariItem.hpp"
#include "kyoshin/cf/CfHikariItemManager.hpp"
#include "monolib/math/CCol4.hpp"
#include "monolib/math/Random.hpp"
#include "nw4r/math/math_types.h"
#include "revolution/GX.h"

// Two item types, each cycling between two colours.
typedef ml::CCol4 HikariColorRows[2][2];

static ml::CVec3 sHikariAnchorPos;

static HikariColorRows sHikariQuadColors0 = {
    {ml::CCol4(255.0f, 102.0f, 114.0f, 155.0f), ml::CCol4(255.0f, 149.0f, 157.0f, 155.0f)},
    {ml::CCol4(32.0f, 170.0f, 255.0f, 100.0f), ml::CCol4(64.0f, 200.0f, 255.0f, 100.0f)}};
static HikariColorRows sHikariQuadColors1 = {
    {ml::CCol4(255.0f, 196.0f, 200.0f, 255.0f), ml::CCol4(255.0f, 215.0f, 218.0f, 255.0f)},
    {ml::CCol4(150.0f, 255.0f, 255.0f, 255.0f), ml::CCol4(200.0f, 255.0f, 255.0f, 255.0f)}};
static HikariColorRows sHikariSparkleColors = {
    {ml::CCol4(255.0f, 102.0f, 114.0f, 0.0f), ml::CCol4(255.0f, 102.0f, 114.0f, 250.0f)},
    {ml::CCol4(32.0f, 170.0f, 255.0f, 0.0f), ml::CCol4(32.0f, 170.0f, 255.0f, 250.0f)}};
static HikariColorRows sHikariParticleColors = {
    {ml::CCol4(255.0f, 96.0f, 100.0f, 0.0f), ml::CCol4(255.0f, 215.0f, 218.0f, 255.0f)},
    {ml::CCol4(32.0f, 190.0f, 255.0f, 0.0f), ml::CCol4(200.0f, 250.0f, 255.0f, 255.0f)}};

// Colour keys: two end times, then one over the length of each span.
static const f32 sHikariRecordColorStops[4] = {21.0f, 40.0f, 1.0f / 21.0f, 1.0f / 19.0f};
static const f32 sHikariSparkleColorStops[4] = {10.0f, 40.0f, 1.0f / 10.0f, 1.0f / 30.0f};
static const f32 sHikariParticleColorStops[4] = {10.0f, 40.0f, 1.0f / 10.0f, 1.0f / 30.0f};

int sHikariQuadCount0;
int sHikariQuadCount1;
int sHikariSparkleCount;
int sHikariParticleCount;

u32 hikariGradColor(f32* progress, const ml::CCol4* colors, const f32* stops, int count);

void hikariResetQuadCountsAndPublishAnchor(const ml::CVec3* anchor) {
    sHikariQuadCount0 = 0;
    sHikariQuadCount1 = 0;
    sHikariSparkleCount = 0;
    sHikariParticleCount = 0;
    sHikariAnchorPos = *anchor;
}

CfHikariItemRecord::CfHikariItemRecord(u32 type) {
    mPos.x = 0.0f;
    mPos.y = 0.0f;
    mPos.z = 0.0f;
    mQuadProgress0 = 0.0f;
    mQuadProgress1 = 0.0f;
    mSpawnTimer = 0.0f;
    mSparkleTimer = 0.0f;
    mFlags = 0;
    mSparkleProgress[0] = 0.0f;
    mSparkleProgress[1] = 0.0f;
    mType = type;
    mQuadColor0 = 0x96FFFFFF;
    mQuadColor1 = 0x20402064;
    mSparkleColor[0] = 0x20AAFF00;
    mSparkleColor[1] = 0x20AAFF64;
}

CfHikariItemRecord::~CfHikariItemRecord() {}

// Start fading the record out; CfHikariItemRecord::tick reports it finished ten
// frames later.
void CfHikariItemRecord::startFade() {
    mFlags |= GLINT_FADING;
    mFadeTimer = 0.0f;
    mSpawnTimer = 0.0f;
}

// Advance a record by delta and queue its quads. Returns TRUE once a fading
// record has nothing left to draw.
BOOL CfHikariItemRecord::tick(f32 delta) {
    BOOL done = TRUE;
    BOOL fading = mFlags & GLINT_FADING;
    BOOL visible = beginFrame();

    if (fading) {
        if (mFadeTimer == 0.0f) {
            for (int i = 0; i < 8; i++) {
                cf::CfHikariItemManager::getInstance()->spawnParticle(&mPos, 0.1f, 1.5f, mType);
            }
        }
        mFadeTimer += delta;
        if (mFadeTimer >= 10.0f) {
            mFadeTimer = 15.0f;
        } else {
            done = FALSE;
            mSpawnTimer += delta;
            if (mSpawnTimer >= 2.0f) {
                mSpawnTimer = 0.0f;
                cf::CfHikariItemManager::getInstance()->spawnParticle(&mPos, 0.1f, 1.5f, mType);
            }
        }
    } else {
        done = FALSE;
        f32 distSq = hikariDistSq(sHikariAnchorPos, mPos);

        // Only pulse near the camera; further away the colours stay put.
        if (distSq <= 2500.0f) {
            mQuadProgress0 += delta;
            mQuadProgress1 += delta;
            mQuadColor0 = hikariGradColor(&mQuadProgress0, sHikariQuadColors0[mType],
                                                  sHikariRecordColorStops, 2);
            mQuadColor1 = hikariGradColor(&mQuadProgress1, sHikariQuadColors1[mType],
                                                  sHikariRecordColorStops, 2);
            mFlags |= GLINT_HAS_COLORS;
        } else if (!(mFlags & GLINT_HAS_COLORS)) {
            mQuadColor0 = hikariGradColor(&mQuadProgress0, sHikariQuadColors0[mType],
                                                  sHikariRecordColorStops, 2);
            mQuadColor1 = hikariGradColor(&mQuadProgress1, sHikariQuadColors1[mType],
                                                  sHikariRecordColorStops, 2);
            mFlags |= GLINT_HAS_COLORS;
        }

        if (visible) {
            mFlags |= GLINT_DRAW_QUAD_0 | GLINT_DRAW_QUAD_1;
            sHikariQuadCount0++;
            sHikariQuadCount1++;
        }

        f32 prev = mSparkleTimer;
        mSparkleTimer += delta;
        if (mSparkleTimer >= sHikariSparkleColorStops[1]) {
            mSparkleTimer = 0.0f;
        }

        if (distSq <= 4225.0f) {
            // One sparkle at the start of the cycle, the other half way.
            if (mSparkleTimer <= 0.0f) {
                mSparkleProgress[0] = 0.0f;
                mFlags |= GLINT_SPARKLE_0;
                mSparkleOffset[0] = 0.75f + 0.005f * ml::math::mtRand(0, 100);
            } else if (prev < 20.0f && mSparkleTimer >= 20.0) {
                mSparkleProgress[1] = 0.0f;
                mFlags |= GLINT_SPARKLE_1;
                mSparkleOffset[1] = 0.75f + 0.005f * ml::math::mtRand(0, 100);
            }

            if (mType == 0 && distSq <= 225.0f) {
                mSpawnTimer += delta;
                if (mSpawnTimer >= 10.0f) {
                    mSpawnTimer = 0.0f;
                    cf::CfHikariItemManager::getInstance()->spawnParticle(&mPos, 0.2f, 2.0f, mType);
                }
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        if (mFlags & (GLINT_SPARKLE_0 << i)) {
            done = FALSE;
            mSparkleProgress[i] += delta;
            mSparkleColor[i] = hikariGradColor(&mSparkleProgress[i],
                                                       sHikariSparkleColors[mType],
                                                       sHikariSparkleColorStops, 2);
            if (mSparkleProgress[i] == 0.0f) {
                mFlags &= ~(GLINT_SPARKLE_0 << i);
            } else if (visible) {
                mFlags |= GLINT_DRAW_SPARKLE_0 << i;
                sHikariSparkleCount++;
            }
        }
    }
    return done;
}

// Queue a record's quads without advancing it.
void CfHikariItemRecord::queue() {
    BOOL fading = mFlags & GLINT_FADING;
    BOOL visible = beginFrame();

    if (!(fading)) {
        if (!(mFlags & GLINT_HAS_COLORS)) {
            mQuadColor0 = hikariGradColor(&mQuadProgress0, sHikariQuadColors0[mType],
                                                  sHikariRecordColorStops, 2);
            mQuadColor1 = hikariGradColor(&mQuadProgress1, sHikariQuadColors1[mType],
                                                  sHikariRecordColorStops, 2);
            mFlags |= GLINT_HAS_COLORS;
        }
        if (visible) {
            mFlags |= GLINT_DRAW_QUAD_0 | GLINT_DRAW_QUAD_1;
            sHikariQuadCount0++;
            sHikariQuadCount1++;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (mFlags & (GLINT_SPARKLE_0 << i)) {
            mSparkleColor[i] = hikariGradColor(&mSparkleProgress[i],
                                                       sHikariSparkleColors[mType],
                                                       sHikariSparkleColorStops, 2);
            if (visible) {
                mFlags |= GLINT_DRAW_SPARKLE_0 << i;
                sHikariSparkleCount++;
            }
        }
    }
}

void CfHikariItemRecord::emitQuad0(const ml::CVec3* corners) {
    if (!(mFlags & GLINT_DRAW_QUAD_0)) {
        return;
    }

    GXPosition3f32(mPos.x + corners[0].x, mPos.y + corners[0].y,
                   mPos.z + corners[0].z);
    GXColor1u32(mQuadColor0);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(mPos.x + corners[1].x, mPos.y + corners[1].y,
                   mPos.z + corners[1].z);
    GXColor1u32(mQuadColor0);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(mPos.x + corners[2].x, mPos.y + corners[2].y,
                   mPos.z + corners[2].z);
    GXColor1u32(mQuadColor0);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(mPos.x + corners[3].x, mPos.y + corners[3].y,
                   mPos.z + corners[3].z);
    GXColor1u32(mQuadColor0);
    GXTexCoord2u8(0, 0);
}

void CfHikariItemRecord::emitQuad1(const ml::CVec3* corners) {
    if (!(mFlags & GLINT_DRAW_QUAD_1)) {
        return;
    }

    GXPosition3f32(mPos.x + corners[0].x, mPos.y + corners[0].y,
                   mPos.z + corners[0].z);
    GXColor1u32(mQuadColor1);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(mPos.x + corners[1].x, mPos.y + corners[1].y,
                   mPos.z + corners[1].z);
    GXColor1u32(mQuadColor1);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(mPos.x + corners[2].x, mPos.y + corners[2].y,
                   mPos.z + corners[2].z);
    GXColor1u32(mQuadColor1);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(mPos.x + corners[3].x, mPos.y + corners[3].y,
                   mPos.z + corners[3].z);
    GXColor1u32(mQuadColor1);
    GXTexCoord2u8(0, 0);
}

// Upright streaks: only the camera's sideways axis is used, and they narrow
// and rise as they progress.
void CfHikariItemRecord::emitSparkle(const ml::CVec3* corners) {
    if (!(mFlags & (GLINT_DRAW_SPARKLE_0 | GLINT_DRAW_SPARKLE_1))) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        if (mFlags & (GLINT_DRAW_SPARKLE_0 << i)) {
            f32 rate = 0.025f * mSparkleProgress[i];
            f32 top = rate + mSparkleOffset[i];
            f32 width = 0.5f * (0.9f - 0.7f * rate);

            nw4r::math::VEC3 left;
            nw4r::math::VEC3 right;
            nw4r::math::VEC3Scale(&right, corners[0], width);
            nw4r::math::VEC3Scale(&left, corners[0], width);
            nw4r::math::VEC3Add(&right, mPos, &right);
            nw4r::math::VEC3Sub(&left, mPos, &left);

            GXPosition3f32(right.x, right.y + top, right.z);
            GXColor1u32(mSparkleColor[i]);
            GXTexCoord2u8(1, 0);

            GXPosition3f32(right.x, right.y + -0.3f, right.z);
            GXColor1u32(mSparkleColor[i]);
            GXTexCoord2u8(1, 1);

            GXPosition3f32(left.x, left.y + -0.3f, left.z);
            GXColor1u32(mSparkleColor[i]);
            GXTexCoord2u8(0, 1);

            GXPosition3f32(left.x, left.y + top, left.z);
            GXColor1u32(mSparkleColor[i]);
            GXTexCoord2u8(0, 0);
        }
    }
}

// Blend a cyclic colour ramp. stops holds count end times followed by count
// inverse span lengths; progress wraps to 0 past the last one.
u32 hikariGradColor(f32* progress, const ml::CCol4* colors, const f32* stops, int count) {
    ml::CCol4 color;

    if (*progress >= *(stops + count - 1)) {
        *progress = 0.0f;
        color.r = colors[0].r;
        color.g = colors[0].g;
        color.b = colors[0].b;
        color.a = colors[0].a;
    } else {
        f32 start = 0.0f;
        for (int i = 0; i < count; i++) {
            if (*progress <= stops[i]) {
                f32 t = (*progress - start) * stops[i + count];
                f32 inv = 1.0f - (*progress - start) * stops[i + count];
                const ml::CCol4& from = colors[i];
                const ml::CCol4& to = colors[(i + 1) % count];
                color.r = t * to.r + inv * from.r;
                color.g = t * to.g + inv * from.g;
                color.b = t * to.b + inv * from.b;
                color.a = t * to.a + inv * from.a;
                break;
            }
            start = stops[i];
        }
    }

    return ((int)color.r << 24) | ((int)color.g << 16) | ((int)color.b << 8) | (int)color.a;
}

void CfHikariParticle::init(const ml::CVec3* pos, f32 rise, s16 type) {
    field_1C = 0;
    mType = type;
    mPos = *pos;
    mVelocity.x = 0.001f * ml::math::mtRand(-10, 10);
    mVelocity.y = 0.002f * ml::math::mtRand(3, 8) * rise;
    mVelocity.z = 0.001f * ml::math::mtRand(-10, 10);
    mProgress = 0.0f;
}

void CfHikariParticle::queue() {
    sHikariParticleCount++;
}

// Move a particle along; TRUE when its life is over.
BOOL CfHikariParticle::move(f32 delta) {
    mProgress += delta;
    if (mProgress >= 40.0f) {
        return TRUE;
    }
    nw4r::math::VEC3Add(mPos, mPos, mVelocity);
    sHikariParticleCount++;
    return FALSE;
}

void CfHikariParticle::emit(ml::CVec3* corners) {
    u32 color = hikariGradColor(&mProgress, sHikariParticleColors[mType],
                                sHikariParticleColorStops, 2);

    // Grow from 0.05 to 0.45, then shrink back.
    f32 scale;
    if (mProgress < sHikariParticleColorStops[0]) {
        scale = 0.05f + 0.4f * mProgress * sHikariParticleColorStops[2];
    } else {
        scale = 0.45f - 0.4f * (mProgress - sHikariParticleColorStops[0]) * sHikariParticleColorStops[3];
    }

    nw4r::math::VEC3 scaled[4];
    for (int i = 0; i < 4; i++) {
        hikariScale(&scaled[i], corners[i], scale);
    }

    GXPosition3f32(mPos.x + scaled[0].x, mPos.y + scaled[0].y,
                   mPos.z + scaled[0].z);
    GXColor1u32(color);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(mPos.x + scaled[1].x, mPos.y + scaled[1].y,
                   mPos.z + scaled[1].z);
    GXColor1u32(color);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(mPos.x + scaled[2].x, mPos.y + scaled[2].y,
                   mPos.z + scaled[2].z);
    GXColor1u32(color);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(mPos.x + scaled[3].x, mPos.y + scaled[3].y,
                   mPos.z + scaled[3].z);
    GXColor1u32(color);
    GXTexCoord2u8(0, 0);
}
