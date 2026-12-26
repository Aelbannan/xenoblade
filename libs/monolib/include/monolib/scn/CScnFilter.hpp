#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

// Scene filter base class (size: 0x18)
// Manages a visual filter effect with configurable parameters.
struct CScnFilterCallback; // fwd; told when the time of a filter is over
class CScn;               // owning scene, passed to the filter virtuals by CScnFilterMan

struct CScnFilter {
    CScnFilter();
    virtual ~CScnFilter();

    // Retail vtable: [RTTI, 0, dtor, updateTime, drawFilter].
    virtual void updateTime(CScn* scene);
    virtual void drawFilter(CScn* scene) = 0;

    u8 getState() { return mEnabled; }
    bool isUpdateEnabled() { return !mFlags.test(1); }
    bool isRenderEnabled() { return mFlags.test(2); }

    // vtable at 0x00
    u8 mEnabled;      // 0x04
    u8 pad_05[3];
    CFlag32 mFlags;   // 0x08
    volatile u32 mDuration; // 0x0C name-guess: frames the filter lasts, 0 without end (volatile: retail reads it again)
    f32 mElapsed;     // 0x10 name-guess: frames since the start
    CScnFilterCallback* mEndCallback; // 0x14
}; // size = 0x18
