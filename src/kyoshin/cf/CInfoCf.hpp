#pragma once

#include <types.h>

namespace cf {

// What the realtime events need to know about the running game (size 0x14, member of
// cf::CTaskREvent): whether an event may start now, and the memory it may use.
class CInfoCf {
public:
    enum {
        FLAG_CAN_START = 0x1,  // set by refreshSettings from the game flags
        FLAG_STARTED = 0x2     // set when the sequence takes the event over
    };

    CInfoCf();
    virtual ~CInfoCf();

    // The memory for the event, as read by the last refreshSettings (name-guess).
    static void* getPreloadBuffer();
    static u32 getPreloadSize();

    // Empty in retail; called when an event may not start. Its meaning is unknown.
    void InfoCfNoopVirt();

    // Marks the event as started, which also withdraws the permission (name-guess).
    static void setStarted();

    void refreshSettings();
    static u32 getGameFlags();

    static CInfoCf* sInstance;

    u32 mFlags;            // 0x04
    u32 mGameFlags;        // 0x08
    void* mPreloadBuffer;  // 0x0C
    u32 mPreloadSize;      // 0x10
};

} // namespace cf
