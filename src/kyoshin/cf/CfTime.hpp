#pragma once

#include <types.h>

// Play clock, calendar and frame timer (name-guess for the file). A file beside CfTFile.cpp: their data shows two
// string pools.
int findTimeOfDay(u16 hour, u16 minute);
int getTimeOfDayStart(int mode);
void setPlayClock(u32 hour, u32 minute, u32 second);
void setPlayClockMinute(u32 minute);
void setPlayClockHour(u32 hour);
float getPlayClockTime();
void updatePlayClock();
void resetPlayClock(float v);

// File event frame timer: 60 Hz sub-second counter (0-59), second counter (0-59) and
// minute counter (0-9999) packed in one word.
union CfFrameTimer {
    CfFrameTimer() : raw(0) {}

    u32 raw;
    struct {
        u32 min : 20;    // bits 12-31
        u32 sec : 6;     // bits 6-11
        u32 subsec : 6;  // bits 0-5
    };
};

extern CfFrameTimer gCfTFrameTimer;

extern u32 gCfTEventFrameCounter;
extern float gCfTPlayClockSeconds;
extern float gCfTPlayClockPrevSeconds;
extern float gCfTPlayClockRemainder;
// name-guess: bits of the flags of the play clock.
enum PlayClockFlag {
    PLAY_CLOCK_PAUSED = 0x1,
    PLAY_CLOCK_PAL = 0x2
};
extern u8 gCfTPlayClockFlags; // PlayClockFlag. name-guess
extern u32 gCfTClockDisplayFrame;

extern float gCfTPlayRate;
extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern u16 gCfTFrameCounter[4];

// Fallback time tables indexed by display mode.
extern u16 gCfTFallbackHourTable[6];
extern u16 gCfTFallbackMinuteTable[6];

// name-guess, defined in CfTime.cpp.
extern const float gCfTFrameRate;

// The play clock and the timer of the file event (CfTime.cpp).
float getPlayClockRate();
// name-guess: PAL runs at 50 frames, so the clock goes 1.2 times as fast.
void setPlayClockPal(int isPal);
bool isTvPal();
u16 getPlayClock(u16* hour, u16* minute);
bool isDayTime();
int getPlayClockHour();
int getPlayClockMinute();
int getPlayClockSecond();
u32 getPlayClockSpeed();
int getClockTimeOfDay();
void advanceFrameTimer();
u32 getFrameTimer();
void setFrameTimer(u32* value);
void resetEventClock();
void setPlayClockSpeed(int val);
