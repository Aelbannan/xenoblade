#pragma once

#include <types.h>

// name-guess: a table of 32 entries in the data of the characters.
struct CEventDataTable {
    // Each slot's clock is set to 12:00, its weather cleared, and each of
    // its 8 rows zeroed (word) and set to 1 (5 bytes). (CTaskREvent.cpp)
    void init();

    u8 mBytes[32][8][5];     // +0x000 (32 x 0x28)
    u32 mWords[32][8];       // +0x500 (32 x 0x20)
    u8 mWeather[32];         // +0x900 getWeather at the event
    u16 mClock[32];          // +0x920 time at the event: hour << 8 | minute
};
