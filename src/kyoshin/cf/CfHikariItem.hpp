#pragma once

#include <types.h>
#include "monolib/math/CVec3.hpp"

// Hikari (item glint) records and their billboard emitters: the unit after
// CfHikariItemManager, which owns the records and drives the passes below.

// Vector functions. With direct calls of VEC3Scale, VEC3Add and VEC3Sub the code of both files that use them changes.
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
    // name-guess: bits of mFlags.
    enum GlintFlag {
        GLINT_DRAW_QUAD_0 = 0x1, // the first four: drawn in this frame
        GLINT_DRAW_QUAD_1 = 0x2,
        GLINT_DRAW_SPARKLE_0 = 0x4,
        GLINT_DRAW_SPARKLE_1 = 0x8,
        GLINT_SPARKLE_0 = 0x10, // rises
        GLINT_SPARKLE_1 = 0x20,
        GLINT_FADING = 0x40,
        GLINT_HIDDEN = 0x80,
        GLINT_HAS_COLORS = 0x100
    };

    CfHikariItemRecord(u32 type);
    ~CfHikariItemRecord();

    // Clear the drawn bits for a new frame; TRUE unless the record is hidden.
    BOOL beginFrame() {
        u16 flags = mFlags;
        mFlags = flags & ~(GLINT_DRAW_QUAD_0 | GLINT_DRAW_QUAD_1 | GLINT_DRAW_SPARKLE_0 | GLINT_DRAW_SPARKLE_1);
        return !(flags & GLINT_HIDDEN);
    }

    void startFade();
    BOOL tick(f32 delta);
    void queue();
    // corners: the four corner offsets of a camera-facing quad.
    void emitQuad0(const ml::CVec3* corners);
    void emitQuad1(const ml::CVec3* corners);
    void emitSparkle(const ml::CVec3* corners);

    /* 0x00 */ ml::CVec3 mPos;
    /* 0x0C */ f32 mQuadProgress0;    // colour progress of quad 0
    /* 0x10 */ f32 mQuadProgress1;    // colour progress of quad 1
    /* 0x14 */ f32 mSpawnTimer;       // time to the next particle
    /* 0x18 */ f32 mSparkleTimer;     // sparkle cycle timer
    /* 0x1C */ f32 mFadeTimer;        // fade-out timer
    /* 0x20 */ f32 mSparkleProgress[2];
    /* 0x28 */ f32 mSparkleOffset[2];
    /* 0x30 */ u32 mQuadColor0;
    /* 0x34 */ u32 mQuadColor1;
    /* 0x38 */ u32 mSparkleColor[2];
    /* 0x40 */ s16 mType;             // colour row
    /* 0x42 */ u16 mFlags;            // GlintFlag
};

// Drifting particle; the manager holds a ring of 0x80.
struct CfHikariParticle {

    void init(const ml::CVec3* pos, f32 rise, s16 type);
    void queue();
    BOOL move(f32 delta);
    void emit(ml::CVec3* corners);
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
