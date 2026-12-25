#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

// Hikari (item glint) records and their billboard emitters: the unit after
// CfHikariItemManager, which owns the records and drives the passes below.

// Vector helpers over the nw4r kernels. Retail inlines these one level deeper
// than direct VEC3Scale/VEC3Add/VEC3Sub calls in both glint units, so the
// callers match only through them.
inline void hikariScale(nw4r::math::VEC3* out, const nw4r::math::VEC3* in, f32 scale) {
    nw4r::math::VEC3Scale(out, in, scale);
}

inline void hikariAdd(nw4r::math::VEC3* out, const nw4r::math::VEC3* a, const nw4r::math::VEC3* b) {
    nw4r::math::VEC3Add(out, a, b);
}

inline f32 hikariDistSq(const nw4r::math::VEC3* a, const nw4r::math::VEC3* b) {
    nw4r::math::VEC3 diff;
    nw4r::math::VEC3Sub(&diff, a, b);
    return nw4r::math::VEC3LenSq(&diff);
}

// One item's glint: two pulsing quads and two rising sparkles.
struct CfHikariItemRecord {
    CfHikariItemRecord(u32 type);
    ~CfHikariItemRecord();

    // Clear the drawn bits for a new frame; TRUE unless the record is hidden.
    BOOL beginFrame() {
        u16 flags = mFlags;
        mFlags = flags & ~0xF;
        return !(flags & 0x80);
    }

    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ f32 mQuadProgress0;    // colour progress of quad 0
    /* 0x10 */ f32 mQuadProgress1;    // colour progress of quad 1
    /* 0x14 */ f32 mSpawnTimer;       // time to the next particle
    /* 0x18 */ f32 mSparkleTimer;     // sparkle cycle timer
    /* 0x1C */ f32 mFadeTimer;        // fade-out timer (flag 0x40)
    /* 0x20 */ f32 mSparkleProgress[2];
    /* 0x28 */ f32 mSparkleOffset[2];
    /* 0x30 */ u32 mQuadColor0;
    /* 0x34 */ u32 mQuadColor1;
    /* 0x38 */ u32 mSparkleColor[2];
    /* 0x40 */ s16 mType;             // colour row
    /* 0x42 */ u16 mFlags;            // bits 0-3: drawn this frame; 0x10/0x20: sparkle live;
                                      // 0x40: fading out; 0x80: hidden; 0x100: colours set
};

// Drifting particle; the manager holds a ring of 0x80.
struct CfHikariParticle {
    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ ml::CVec3 mVelocity;
    /* 0x18 */ f32 mProgress;
    /* 0x1C */ u16 field_1C;          // only cleared
    /* 0x1E */ s16 mType;             // colour row
};

// Quads queued for each draw pass since the last reset.
extern int sHikariQuadCount0;
extern int sHikariQuadCount1;
extern int sHikariSparkleCount;
extern int sHikariParticleCount;

void hikariResetQuadCountsAndPublishAnchor(const ml::CVec3* anchor); // name-guess
void hikariStartFade(CfHikariItemRecord* record);
BOOL hikariTickRecord(CfHikariItemRecord* record, f32 delta);
void hikariQueueRecord(CfHikariItemRecord* record);
// corners: the four corner offsets of a camera-facing quad.
void hikariEmitQuad0(CfHikariItemRecord* record, const ml::CVec3* corners);
void hikariEmitQuad1(CfHikariItemRecord* record, const ml::CVec3* corners);
void hikariEmitSparkle(CfHikariItemRecord* record, const ml::CVec3* corners);
void hikariInitParticle(CfHikariParticle* particle, const ml::CVec3* pos, f32 rise, s16 type);
void hikariQueueParticle(CfHikariParticle* particle);
BOOL hikariMoveParticle(CfHikariParticle* particle, f32 delta);
void hikariEmitParticle(CfHikariParticle* particle, ml::CVec3* corners);
