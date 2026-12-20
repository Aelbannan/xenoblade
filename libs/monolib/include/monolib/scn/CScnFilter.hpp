#pragma once

#include <types.h>
#include "monolib/util/flagword.hpp"

// Scene filter base class (size: 0x18)
// Manages a visual filter effect with configurable parameters.
struct CScnFilterCallback; // fwd; overflow callback at +0x14
struct CScnFilterHost;     // fwd; render/update host passed to the filter virtuals

struct CScnFilter {
    CScnFilter();
    virtual ~CScnFilter();

    // Retail vtable: [RTTI, 0, dtor, updateIntensity, drawFilter].
    virtual void updateIntensity(CScnFilterHost* host);
    virtual void drawFilter(CScnFilterHost* host) = 0;

    u8 getState() { return mEnabled; }
    s32 isUpdateEnabled() { return testFlagMask(&mFlags, 1) == 0; }
    s32 isRenderEnabled() { return testFlagMask(&mFlags, 2); }

    // vtable at 0x00
    u8 mEnabled;      // 0x04
    u8 pad_05[3];
    u32 mFlags;       // 0x08
    volatile u32 mUnk0C; // 0x0C (unsigned; retail uses unsigned int-to-float trick)
                         // written from the scene callback thread; retail re-reads it
    f32 mIntensity;   // 0x10
    CScnFilterCallback* mUnk14; // 0x14
}; // size = 0x18
