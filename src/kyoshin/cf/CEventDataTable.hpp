#pragma once

#include <types.h>

// name-guess: what the party wore, the weather and the time at 32 events, so that they look the same when
// they are watched again (CTaskREvent.cpp). It is part of the save.
struct CEventDataTable {
    // 12:00, no weather, the first outfits and no weapons.
    void init();

    u8 mOutfits[32][8][5];   // +0x000 by event, character and part: variant of the model
    u32 mWeapons[32][8];     // +0x500 by event and character: resource token
    u8 mWeather[32];         // +0x900 getWeather at the event
    u16 mClock[32];          // +0x920 time at the event: hour << 8 | minute
};
