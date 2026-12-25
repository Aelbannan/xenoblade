#include "kyoshin/cf/code_802B371C.hpp"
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

// Start fading the record out; hikariTickRecord reports it finished ten
// frames later.
void hikariStartFade(CfHikariItemRecord* record) {
    record->mFlags |= 0x40;
    record->mFadeTimer = 0.0f;
    record->mSpawnTimer = 0.0f;
}

// Advance a record by delta and queue its quads. Returns TRUE once a fading
// record has nothing left to draw.
BOOL hikariTickRecord(CfHikariItemRecord* record, f32 delta) {
    BOOL done = TRUE;
    BOOL fading = record->mFlags & 0x40;
    BOOL visible = record->beginFrame();

    if (fading) {
        if (record->mFadeTimer == 0.0f) {
            for (int i = 0; i < 8; i++) {
                hikariSpawnParticle(ClearMenu_GetGlobal10(), &record->mPos, 0.1f, 1.5f, record->mType);
            }
        }
        record->mFadeTimer += delta;
        if (record->mFadeTimer >= 10.0f) {
            record->mFadeTimer = 15.0f;
        } else {
            done = FALSE;
            record->mSpawnTimer += delta;
            if (record->mSpawnTimer >= 2.0f) {
                record->mSpawnTimer = 0.0f;
                hikariSpawnParticle(ClearMenu_GetGlobal10(), &record->mPos, 0.1f, 1.5f, record->mType);
            }
        }
    } else {
        done = FALSE;
        f32 distSq = hikariDistSq(sHikariAnchorPos, record->mPos);

        // Only pulse near the camera; further away the colours stay put.
        if (distSq <= 2500.0f) {
            record->mQuadProgress0 += delta;
            record->mQuadProgress1 += delta;
            record->mQuadColor0 = hikariGradColor(&record->mQuadProgress0, sHikariQuadColors0[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mQuadColor1 = hikariGradColor(&record->mQuadProgress1, sHikariQuadColors1[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mFlags |= 0x100;
        } else if (!(record->mFlags & 0x100)) {
            record->mQuadColor0 = hikariGradColor(&record->mQuadProgress0, sHikariQuadColors0[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mQuadColor1 = hikariGradColor(&record->mQuadProgress1, sHikariQuadColors1[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mFlags |= 0x100;
        }

        if (visible) {
            record->mFlags |= 0x3;
            sHikariQuadCount0++;
            sHikariQuadCount1++;
        }

        f32 prev = record->mSparkleTimer;
        record->mSparkleTimer += delta;
        if (record->mSparkleTimer >= sHikariSparkleColorStops[1]) {
            record->mSparkleTimer = 0.0f;
        }

        if (distSq <= 4225.0f) {
            // One sparkle at the start of the cycle, the other half way.
            if (record->mSparkleTimer <= 0.0f) {
                record->mSparkleProgress[0] = 0.0f;
                record->mFlags |= 0x10;
                record->mSparkleOffset[0] = 0.75f + 0.005f * ml::math::mtRand(0, 100);
            } else if (prev < 20.0f && record->mSparkleTimer >= 20.0) {
                record->mSparkleProgress[1] = 0.0f;
                record->mFlags |= 0x20;
                record->mSparkleOffset[1] = 0.75f + 0.005f * ml::math::mtRand(0, 100);
            }

            if (record->mType == 0 && distSq <= 225.0f) {
                record->mSpawnTimer += delta;
                if (record->mSpawnTimer >= 10.0f) {
                    record->mSpawnTimer = 0.0f;
                    hikariSpawnParticle(ClearMenu_GetGlobal10(), &record->mPos, 0.2f, 2.0f, record->mType);
                }
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        if (record->mFlags & (0x10 << i)) {
            done = FALSE;
            record->mSparkleProgress[i] += delta;
            record->mSparkleColor[i] = hikariGradColor(&record->mSparkleProgress[i],
                                                       sHikariSparkleColors[record->mType],
                                                       sHikariSparkleColorStops, 2);
            if (record->mSparkleProgress[i] == 0.0f) {
                record->mFlags &= ~(0x10 << i);
            } else if (visible) {
                record->mFlags |= 0x4 << i;
                sHikariSparkleCount++;
            }
        }
    }
    return done;
}

// Queue a record's quads without advancing it.
void hikariQueueRecord(CfHikariItemRecord* record) {
    BOOL fading = record->mFlags & 0x40;
    BOOL visible = record->beginFrame();

    if (!(fading)) {
        if (!(record->mFlags & 0x100)) {
            record->mQuadColor0 = hikariGradColor(&record->mQuadProgress0, sHikariQuadColors0[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mQuadColor1 = hikariGradColor(&record->mQuadProgress1, sHikariQuadColors1[record->mType],
                                                  sHikariRecordColorStops, 2);
            record->mFlags |= 0x100;
        }
        if (visible) {
            record->mFlags |= 0x3;
            sHikariQuadCount0++;
            sHikariQuadCount1++;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (record->mFlags & (0x10 << i)) {
            record->mSparkleColor[i] = hikariGradColor(&record->mSparkleProgress[i],
                                                       sHikariSparkleColors[record->mType],
                                                       sHikariSparkleColorStops, 2);
            if (visible) {
                record->mFlags |= 0x4 << i;
                sHikariSparkleCount++;
            }
        }
    }
}

void hikariEmitQuad0(CfHikariItemRecord* record, const ml::CVec3* corners) {
    if (!(record->mFlags & 0x1)) {
        return;
    }

    GXPosition3f32(record->mPos.x + corners[0].x, record->mPos.y + corners[0].y,
                   record->mPos.z + corners[0].z);
    GXColor1u32(record->mQuadColor0);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(record->mPos.x + corners[1].x, record->mPos.y + corners[1].y,
                   record->mPos.z + corners[1].z);
    GXColor1u32(record->mQuadColor0);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(record->mPos.x + corners[2].x, record->mPos.y + corners[2].y,
                   record->mPos.z + corners[2].z);
    GXColor1u32(record->mQuadColor0);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(record->mPos.x + corners[3].x, record->mPos.y + corners[3].y,
                   record->mPos.z + corners[3].z);
    GXColor1u32(record->mQuadColor0);
    GXTexCoord2u8(0, 0);
}

void hikariEmitQuad1(CfHikariItemRecord* record, const ml::CVec3* corners) {
    if (!(record->mFlags & 0x2)) {
        return;
    }

    GXPosition3f32(record->mPos.x + corners[0].x, record->mPos.y + corners[0].y,
                   record->mPos.z + corners[0].z);
    GXColor1u32(record->mQuadColor1);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(record->mPos.x + corners[1].x, record->mPos.y + corners[1].y,
                   record->mPos.z + corners[1].z);
    GXColor1u32(record->mQuadColor1);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(record->mPos.x + corners[2].x, record->mPos.y + corners[2].y,
                   record->mPos.z + corners[2].z);
    GXColor1u32(record->mQuadColor1);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(record->mPos.x + corners[3].x, record->mPos.y + corners[3].y,
                   record->mPos.z + corners[3].z);
    GXColor1u32(record->mQuadColor1);
    GXTexCoord2u8(0, 0);
}

// Upright streaks: only the camera's sideways axis is used, and they narrow
// and rise as they progress.
void hikariEmitSparkle(CfHikariItemRecord* record, const ml::CVec3* corners) {
    if (!(record->mFlags & 0xC)) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        if (record->mFlags & (0x4 << i)) {
            f32 rate = 0.025f * record->mSparkleProgress[i];
            f32 top = rate + record->mSparkleOffset[i];
            f32 width = 0.5f * (0.9f - 0.7f * rate);

            nw4r::math::VEC3 left;
            nw4r::math::VEC3 right;
            nw4r::math::VEC3Scale(&right, corners[0], width);
            nw4r::math::VEC3Scale(&left, corners[0], width);
            nw4r::math::VEC3Add(&right, record->mPos, &right);
            nw4r::math::VEC3Sub(&left, record->mPos, &left);

            GXPosition3f32(right.x, right.y + top, right.z);
            GXColor1u32(record->mSparkleColor[i]);
            GXTexCoord2u8(1, 0);

            GXPosition3f32(right.x, right.y + -0.3f, right.z);
            GXColor1u32(record->mSparkleColor[i]);
            GXTexCoord2u8(1, 1);

            GXPosition3f32(left.x, left.y + -0.3f, left.z);
            GXColor1u32(record->mSparkleColor[i]);
            GXTexCoord2u8(0, 1);

            GXPosition3f32(left.x, left.y + top, left.z);
            GXColor1u32(record->mSparkleColor[i]);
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

void hikariInitParticle(CfHikariParticle* particle, const ml::CVec3* pos, f32 rise, s16 type) {
    particle->field_1C = 0;
    particle->mType = type;
    particle->mPos = *pos;
    particle->mVelocity.x = 0.001f * ml::math::mtRand(-10, 10);
    particle->mVelocity.y = 0.002f * ml::math::mtRand(3, 8) * rise;
    particle->mVelocity.z = 0.001f * ml::math::mtRand(-10, 10);
    particle->mProgress = 0.0f;
}

void hikariQueueParticle(CfHikariParticle* particle) {
    sHikariParticleCount++;
}

// Move a particle along; TRUE when its life is over.
BOOL hikariMoveParticle(CfHikariParticle* particle, f32 delta) {
    particle->mProgress += delta;
    if (particle->mProgress >= 40.0f) {
        return TRUE;
    }
    nw4r::math::VEC3Add(particle->mPos, particle->mPos, particle->mVelocity);
    sHikariParticleCount++;
    return FALSE;
}

void hikariEmitParticle(CfHikariParticle* particle, ml::CVec3* corners) {
    u32 color = hikariGradColor(&particle->mProgress, sHikariParticleColors[particle->mType],
                                sHikariParticleColorStops, 2);

    // Grow from 0.05 to 0.45, then shrink back.
    f32 scale;
    if (particle->mProgress < sHikariParticleColorStops[0]) {
        scale = 0.05f + 0.4f * particle->mProgress * sHikariParticleColorStops[2];
    } else {
        scale = 0.45f - 0.4f * (particle->mProgress - sHikariParticleColorStops[0]) * sHikariParticleColorStops[3];
    }

    nw4r::math::VEC3 scaled[4];
    for (int i = 0; i < 4; i++) {
        hikariScale(&scaled[i], corners[i], scale);
    }

    GXPosition3f32(particle->mPos.x + scaled[0].x, particle->mPos.y + scaled[0].y,
                   particle->mPos.z + scaled[0].z);
    GXColor1u32(color);
    GXTexCoord2u8(1, 0);

    GXPosition3f32(particle->mPos.x + scaled[1].x, particle->mPos.y + scaled[1].y,
                   particle->mPos.z + scaled[1].z);
    GXColor1u32(color);
    GXTexCoord2u8(1, 1);

    GXPosition3f32(particle->mPos.x + scaled[2].x, particle->mPos.y + scaled[2].y,
                   particle->mPos.z + scaled[2].z);
    GXColor1u32(color);
    GXTexCoord2u8(0, 1);

    GXPosition3f32(particle->mPos.x + scaled[3].x, particle->mPos.y + scaled[3].y,
                   particle->mPos.z + scaled[3].z);
    GXColor1u32(color);
    GXTexCoord2u8(0, 0);
}
