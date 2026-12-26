#pragma once

#include <types.h>

// The clock and the calendar of the game world, and the play time (name-guess for the file). A file beside
// CfTFile.cpp: their data shows two string pools.
// name-guess: the times of day, named after the columns of the map table (morning_h, daytime_h, evening_h, night_h).
enum TimeOfDay {
    TIME_OF_DAY_MORNING = 1,
    TIME_OF_DAY_DAY = 2,
    TIME_OF_DAY_EVENING = 3,
    TIME_OF_DAY_NIGHT = 4,
    TIME_OF_DAY_END = 5
};

int findTimeOfDay(u16 hour, u16 minute); // a TimeOfDay, like all of them
int getTimeOfDayStart(int timeOfDay);
void setPlayClock(u32 hour, u32 minute, u32 second);
void setPlayClockMinute(u32 minute);
void setPlayClockHour(u32 hour);
float getPlayClockStep(); // in the last frame. name-guess
void updatePlayClock();
void resetPlayClock(float v);

// The play time, up to 9999 hours.
union CfPlayTime {
    CfPlayTime() : raw(0) {}

    u32 raw;
    struct {
        u32 hours : 20;
        u32 minutes : 6;
        u32 seconds : 6;
    };
};

extern CfPlayTime gCfTPlayTime;

extern u32 gCfTSceneFrames; // frames in which the scene moved. name-guess
// The clock counts 1800 units per hour, 30 per minute.
extern float gCfTPlayClock;
extern float gCfTPlayClockPrev;
extern float gCfTPlayClockRemainder;
// name-guess: bits of the flags of the play clock.
enum PlayClockFlag {
    PLAY_CLOCK_PAUSED = 0x1,
    PLAY_CLOCK_PAL = 0x2
};
extern u8 gCfTPlayClockFlags; // PlayClockFlag. name-guess
extern u32 gCfTPlayTimeFrames; // since the last second of the play time

extern float gCfTPlayRate;
extern u16 gCfTCalendarDay;
extern u16 gCfTCalendarYear;
extern u16 gCfTPlayClockSpeed[4];

// Begin of the times of day on a map without a table.
extern u16 gCfTFallbackHourTable[6];
extern u16 gCfTFallbackMinuteTable[6];

// name-guess, defined in CfTime.cpp.
extern const float gCfTFrameRate;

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
void advancePlayTime();
u32 getPlayTime();
void setPlayTime(u32* value);
void resetClocks();
void setPlayClockSpeed(int val);
