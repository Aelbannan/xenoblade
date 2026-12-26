#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <math.h>

// The play clock, the calendar and the play time in frames.

// name-guess; CfResReloadImpl uses the constant, too.
const float gCfTFrameRate = 30.0f;
u32 gCfTSceneFrames;
f32 gCfTPlayClock;
f32 gCfTPlayClockPrev;
f32 gCfTPlayClockRemainder;
u8 gCfTPlayClockFlags;
u32 gCfTPlayTimeFrames;
CfPlayTime gCfTPlayTime;
f32 gCfTPlayRate = 1.0f;
u16 gCfTCalendarDay = 1;
u16 gCfTCalendarYear = 1;
u16 gCfTPlayClockSpeed[4] = {1, 0, 0, 0};
u16 gCfTFallbackHourTable[6] = {6, 12, 18, 0, 0, 0};
u16 gCfTFallbackMinuteTable[6] = {30, 30, 30, 30, 0, 0};

float getPlayClockRate() { return gCfTPlayRate; }

void setPlayClockPal(int isPal) {
    if (isPal != 0) {
        unsigned char val = gCfTPlayClockFlags;
        float rate = 1.2f;
        val |= PLAY_CLOCK_PAL;
        gCfTPlayClockFlags = val;
        gCfTPlayRate = rate;
    } else {
        // Clears every other flag and keeps this one, probably a mistake.
        unsigned char val = gCfTPlayClockFlags;
        float rate = 1.0f;
        val &= PLAY_CLOCK_PAL;
        gCfTPlayClockFlags = val;
        gCfTPlayRate = rate;
    }
}

bool isTvPal() { return CDeviceVI::isTvFormatPal(); }

// How far the clock went in the last frame.
float getPlayClockStep() {
    if (gCfTPlayClock < gCfTPlayClockPrev) {
        return gCfTPlayRate * (float)gCfTPlayClockSpeed[0];
    }
    return gCfTPlayClock - gCfTPlayClockPrev;
}

// Advances the clock by one frame, and the calendar when a day is over.
void updatePlayClock() {
    if (cf::CfRes::getScene()) {
        gCfTPlayRate = cf::CfRes::getScene()->getFrameDelta();
    }
    int paused = gCfTPlayClockFlags & PLAY_CLOCK_PAUSED;
    float oldClock = gCfTPlayClock;
    gCfTPlayClockPrev = oldClock;
    if (!paused) {
        // Advances the clock. What the addition loses is kept in gCfTPlayClockRemainder.
        float delta = gCfTPlayRate * (float)(u32)gCfTPlayClockSpeed[0];
        float sum = gCfTPlayClockRemainder + delta;
        gCfTPlayClock = oldClock + sum;
        float error = gCfTPlayClock - oldClock;
        gCfTPlayClockRemainder = sum - error;
        oldClock = gCfTPlayClock;
    }
    if ((float)(double)oldClock >= 43200.0f) {
        if (++gCfTCalendarDay > 365) {
            gCfTCalendarDay = 1;
            if (++gCfTCalendarYear > 9999) {
                gCfTCalendarYear = 9999;
            }
        }
        // Keeps what goes beyond midnight.
        float t = (float)fmod(gCfTPlayClock, 43200.0);
        gCfTPlayClockRemainder = 0.0f;
        gCfTPlayClock = t;
    }
}

void resetPlayClock(float v) {
    float c = 0.0f;
    gCfTPlayClock = v;
    gCfTPlayClockPrev = v;
    gCfTPlayClockRemainder = c;
}

// Sets the clock. The seconds are not used, and the old time of day is computed for nothing.
void setPlayClock(u32 hour, u32 minute, u32 second) {
    int y;
    int x = (int)(float)fmod(gCfTPlayClock / 1800.0f, 24.0);
    y = (int)(float)fmod(gCfTPlayClock / 30.0f, 60.0);
    // The result is not used.
    fmod(gCfTPlayClock, 43200.0);
    findTimeOfDay((u16)x, (u16)y);
    gCfTPlayClockPrev = gCfTPlayClock;
    gCfTPlayClock = 1800.0f * (float)hour + 30.0f * (float)minute;
    gCfTPlayClockRemainder = 0.0f;
}

// Sets the hour and keeps the minute.
void setPlayClockHour(u32 hour) {
    float minute = (float)fmod(gCfTPlayClock / 30.0f, 60.0);
    gCfTPlayClock = 1800.0f * (float)hour + 30.0f * minute;
    gCfTPlayClockRemainder = 0.0f;
}

// Sets the minute. The part for the hour is computed with the same formula (/30 mod 60), probably a mistake.
void setPlayClockMinute(u32 minute) {
    u16 kept = (int)(float)fmod(gCfTPlayClock / 30.0f, 60.0);
    gCfTPlayClock = 1800.0f * (float)kept + 30.0f * (float)minute;
    gCfTPlayClockRemainder = 0.0f;
}

// The hour and the minute; returns the second of the day, cut to 16 bits.
u16 getPlayClock(u16* hour, u16* minute) {
    *hour = (u16)(int)(float)fmod(gCfTPlayClock / 1800.0f, 24.0);
    *minute = (u16)(int)(float)fmod(gCfTPlayClock / 30.0f, 60.0);
    return (u16)(int)(2.0f * (float)fmod(gCfTPlayClock, 43200.0));
}

// From 6 to 18 o'clock.
bool isDayTime() {
    int hour = (int)(float)fmod(gCfTPlayClock / 1800.0f, 24.0);
    bool result = false;
    // Written with `+ 0x10000`, a plain `- 6` changes the code.
    if ((u16)(hour + 0x10000 - 6) <= 11) {
        result = 1;
    }
    return result;
}

int getPlayClockHour() {
    return (int)(float)fmod(gCfTPlayClock / 1800.0f, 24.0);
}

int getPlayClockMinute() {
    return (int)(float)fmod(gCfTPlayClock / 30.0f, 60.0);
}

int getPlayClockSecond() {
    return (int)(2.0f * (float)fmod(gCfTPlayClock, 30.0));
}

void setPlayClockSpeed(int val) { gCfTPlayClockSpeed[0] = val; }

u32 getPlayClockSpeed() { return gCfTPlayClockSpeed[0]; }

// The minute of the day at which a time of day begins on this map; from the
// fallback tables when there is no map table.
int getTimeOfDayStart(int timeOfDay) {
    CBdat::getInstance();
    BdatHeader* bdat = cf::CfGameManager::getFldMapList();
    int row = (int)cf::CfGameManager::getMapId();
    if (bdat != nullptr) {
        const char* hourColumn = nullptr;
        const char* minuteColumn = nullptr;
        if (timeOfDay == TIME_OF_DAY_MORNING) {
            hourColumn = "morning_h";
            minuteColumn = "morning_m";
        } else if (timeOfDay == TIME_OF_DAY_DAY) {
            hourColumn = "daytime_h";
            minuteColumn = "daytime_m";
        } else if (timeOfDay == TIME_OF_DAY_EVENING) {
            hourColumn = "evening_h";
            minuteColumn = "evening_m";
        } else if (timeOfDay == TIME_OF_DAY_NIGHT) {
            hourColumn = "night_h";
            minuteColumn = "night_m";
        }
        if (hourColumn != nullptr) {
            BdatValue hour = getBdatStringColumnValue(bdat, hourColumn, row);
            BdatValue minute = getBdatStringColumnValue(bdat, minuteColumn, row);
            return hour.b * 60 + minute.b;
        }
    }
    // One entry too far, as the times of day begin with 1: morning gets 12:30.
    return gCfTFallbackHourTable[timeOfDay] * 60 + gCfTFallbackMinuteTable[timeOfDay];
}

// The TimeOfDay of a minute. Each one lasts until the next one begins, also beyond midnight.
int findTimeOfDay(u16 hour, u16 minute) {
    u16 target = minute + hour * 60;
    // By TimeOfDay, the other entries are not used.
    u16 start[10];
    u16 end[10];
    int i;
    for (i = TIME_OF_DAY_MORNING; i <= TIME_OF_DAY_NIGHT; i++) {
        start[i] = (u16)getTimeOfDayStart(i);
    }
    for (i = TIME_OF_DAY_MORNING; i <= TIME_OF_DAY_NIGHT; i++) {
        int next = i + 1;
        if (next >= TIME_OF_DAY_END) next = TIME_OF_DAY_MORNING;
        end[i] = start[next];
    }
    for (i = TIME_OF_DAY_MORNING; i <= TIME_OF_DAY_NIGHT; i++) {
        if (end[i] < start[i]) {
            if (target < (u16)(end[i] + 1440) || (target >= start[i] && target < 1440)) return i;
        } else {
            if (target >= start[i] && target < end[i]) return i;
        }
    }
    return TIME_OF_DAY_NIGHT;
}

int getClockTimeOfDay() {
    int a = (int)(float)fmod(gCfTPlayClock / 1800.0f, 24.0);
    int b = (int)(float)fmod(gCfTPlayClock / 30.0f, 60.0);
    fmod(gCfTPlayClock, 43200.0);
    return findTimeOfDay((u16)a, (u16)b);
}

// Counts the play time that the menus and the save files show; a second has 25 (PAL) or 30 frames.
void advancePlayTime() {
    gCfTPlayTimeFrames++;
    int pal = CDeviceVI::isTvFormatPal();
    if (gCfTPlayTimeFrames >= (pal ? 25 : 30)) {
        gCfTPlayTimeFrames = 0;
        CfPlayTime time;
        time.raw = gCfTPlayTime.raw;
        time.seconds++;
        gCfTPlayTime.raw = time.raw;
        if (time.seconds >= 60) {
            time.seconds = 0;
            time.minutes++;
            gCfTPlayTime.raw = time.raw;
            if (time.minutes >= 60) {
                time.minutes = 0;
                gCfTPlayTime.raw = time.raw;
                if (time.hours < 9999) {
                    time.hours++;
                    gCfTPlayTime.raw = time.raw;
                }
            }
        }
    }
}

u32 getPlayTime() {
    return gCfTPlayTime.raw;
}

void setPlayTime(u32* value) {
    gCfTPlayTime.raw = *value;
}

// Sets everything to the beginning.
void resetClocks() {
    CfPlayTime playTime;
    playTime.raw = gCfTPlayTime.raw;
    gCfTSceneFrames = 0;
    gCfTPlayClock = 0.0f;
    gCfTPlayClockPrev = 0.0f;
    gCfTPlayClockRemainder = 0.0f;
    gCfTCalendarDay = 1;
    gCfTCalendarYear = 1;
    gCfTPlayClockFlags = 0;
    playTime.hours = 0;
    playTime.seconds = 0;
    playTime.minutes = 0;
    gCfTPlayTime.raw = playTime.raw;
    gCfTPlayTimeFrames = 0;
}
