#pragma once

#include <types.h>

#include "kyoshin/Award.hpp"  // countBigTensionChange

// name-guess: the levels of the tension.
enum TensionLevel {
    TENSION_LOWEST = 0, // neither this one nor the highest changes with time
    TENSION_LOW = 1,
    TENSION_NORMAL = 2,
    TENSION_HIGH = 3,
    TENSION_HIGHEST = 4
};

// The tension of a party member: the level and how far it is filled. add() goes on to the next level or back
// to the one before; advance() runs once per second of the battle.
struct CTensionGauge {
    CTensionGauge();
    void advance(f32 delta);
    s16 add(int delta);
    void resetToMid();
    void setThresholds(u8 level1, u8 level2, u8 level3);
    void setScale(f32 scale);

    // Gauge length of the current stage.
    s32 getStageLength() const { return (s32)(mScale * (f32)(u32)mThresholds[mLevel]); }

    // const: the level is read again here, although it was read before.
    s16 getLevel() const { return mLevel; }

    // Move to `level` (clamped to the levels there are) and log the stage change.
    void setLevel(int level) {
        mLevel = level;
        if (mLevel < TENSION_LOWEST) mLevel = TENSION_LOWEST;
        else if (mLevel > TENSION_HIGHEST) mLevel = TENSION_HIGHEST;
        countBigTensionChange(1);
    }

    /* 0x00 */ s16 mValue;
    /* 0x02 */ s16 mLevel;
    /* 0x04 */ u8 mThresholds[5];
    // 0x09..0x0B: natural padding (struct copies skip it)
    /* 0x0C */ f32 mTimer;
    /* 0x10 */ f32 mScale;
};
