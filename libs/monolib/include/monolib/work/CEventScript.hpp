#pragma once

#include <types.h>

// Payload of IWorkEvent::WorkEvent3: script text for the current camera, which
// CScnCameraMan hands to CScriptCode::parseLines. (name-guess)
struct CEventScript {
    enum { ID_CAMERA = 0x15 }; // name-guess: the only id that is handled

    s32 mId;       // 0x0
    u8* mData;     // 0x4
    u32 mDataSize; // 0x8
};
