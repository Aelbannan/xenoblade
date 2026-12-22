#pragma once

#include <types.h>

// Event payload object handed to CScnCameraMan::WorkEvent1: indexed accessors
// resolve the polymorphic value slots (floats, vectors, ...) stored in the
// pointer array at +0x1104.
class CEvent1 {
public:
    f32 getFloatParam(int index);
    void* getPtrParam(int index);

    u8 _00[0x1104];
    void* mPtrArray[1]; // 0x1104 indexed value slots
};
