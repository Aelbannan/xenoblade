#pragma once

#include <types.h>

// Play clock, calendar and frame timer (name-guess for the file). It was part of CfTFile.cpp:
// the data of that range has two string pools and a vtable ahead of plain globals, which two
// translation units give and one does not.
int findTimeOfDay(u16 a, u16 b);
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

// Shared play-time state used by these helpers (sbss).
extern u32 gCfTEventFrameCounter;
extern float gCfTPlayClockSeconds;
extern float gCfTPlayClockPrevSeconds;
extern float gCfTPlayClockRemainder;
extern u8 visionSharedStateFlags;
extern u32 gCfTClockDisplayFrame;

// File-event flags / counters (sdata).
extern float gCfTPlayRate;
extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern u16 gCfTFrameCounter[4];

// Fallback time tables indexed by display mode.
extern u16 gCfTFallbackHourTable[6];
extern u16 gCfTFallbackMinuteTable[6];

// Seconds-per-frame scale (retail .sdata2 global defined in CfTime.cpp).
// name-guess: gCfTFrameRate
extern const float gCfTFrameRate;

// File-event / play-clock helpers defined in CfTime.cpp. Retail mangles these
// as C++ free functions; callers include this header instead of repeating a
// per-TU C-linkage prototype.
float getPlayClockRate();
void func_80069EA8(int param);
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
