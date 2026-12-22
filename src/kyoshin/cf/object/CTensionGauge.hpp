#pragma once

#include <types.h>

#include "kyoshin/code_8028130C.hpp"  // SysWinLog_TickCounter2C

// Party-member tension gauge (CActorParam +0x3358, 0x14 bytes).
//
// mLevel is the tension stage (0..4); mThresholds[mLevel] scaled by mScale is
// the gauge length of the current stage, and mValue is the fill inside it.
// advance() ticks the gauge once per second of battle time; add() moves the
// fill and carries any overflow/underflow into the next/previous stage.
//
// No constructor: retail CActorParam's ctor zeroes these fields one by one
// (its scale starts at 0), so the record is a plain aggregate there. The
// member functions open CActorParam.cpp's .text right after ItemWorkState's
// ctor.
struct CTensionGauge {
    void advance(f32 delta);
    s16 add(int delta);
    void resetToMid();
    void setThresholds(u8 lv1, u8 lv2, u8 lv3);

    // Gauge length of the current stage.
    s32 getStageLength() const { return (s32)(mScale * (f32)(u32)mThresholds[mLevel]); }

    // Const read of the stage: retail re-reads the level here rather than
    // reusing an earlier plain load (const loads are not CSE'd with plain ones).
    s16 getLevel() const { return mLevel; }

    // Move to `level` (clamped to 0..4) and log the stage change.
    void setLevel(int level) {
        mLevel = level;
        if (mLevel < 0) mLevel = 0;
        else if (mLevel > 4) mLevel = 4;
        SysWinLog_TickCounter2C(1);
    }

    /* 0x00 */ s16 mValue;
    /* 0x02 */ s16 mLevel;
    /* 0x04 */ u8 mThresholds[5];
    // 0x09..0x0B: natural padding (struct copies skip it)
    /* 0x0C */ f32 mTimer;
    /* 0x10 */ f32 mScale;
};
