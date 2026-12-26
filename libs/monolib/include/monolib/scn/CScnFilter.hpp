#pragma once

#include <types.h>
#include "monolib/util/CFlag.hpp"

// A full-screen effect of a scene, drawn by CScnFilterMan; it may last for a time only.
struct CScnFilterCallback; // fwd; told when the time of a filter is over
class CScn;               // owning scene, passed to the filter virtuals by CScnFilterMan

struct CScnFilter {
    // name-guess
    enum Flag {
        FLAG_UPDATE = 0x1,  // its time runs
        FLAG_DRAW = 0x2
    };

    CScnFilter();
    virtual ~CScnFilter();

    virtual void updateTime(CScn* scene);
    virtual void drawFilter(CScn* scene) = 0;

    u8 getPriority() { return mPriority; }
    bool isUpdateDisabled() { return !mFlags.test(FLAG_UPDATE); }
    bool isDrawEnabled() { return mFlags.test(FLAG_DRAW); }

    // vtable at 0x00
    u8 mPriority;     // 0x04 name-guess: the lowest is drawn first
    u8 pad_05[3];
    CFlag32 mFlags;   // 0x08
    volatile u32 mDuration; // 0x0C name-guess: frames the filter lasts, 0 without end (volatile: retail reads it again)
    f32 mElapsed;     // 0x10 name-guess: frames since the start
    CScnFilterCallback* mEndCallback; // 0x14
}; // size = 0x18
