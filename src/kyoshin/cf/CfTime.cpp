#include "kyoshin/cf/CfTime.hpp"
#include "kyoshin/plugin/ocBdat.hpp"
#include "kyoshin/cf/CfRes.hpp"
#include "monolib/scn/CScn.hpp"
#include "monolib/device/CDeviceVI.hpp"
#include "kyoshin/cf/CfGameManager.hpp"
#include <math.h>

// Play clock, calendar and frame-timer state (.sbss/.sdata).
// Seconds-per-frame scale shared with CfResReloadImpl (retail global .sdata2
// object ahead of the TU's literal pool; local uses fold to the 30.0f literal).
// name-guess: gCfTFrameRate
extern const float gCfTFrameRate = 30.0f;
u32 gCfTEventFrameCounter;
f32 gCfTPlayClockSeconds;
f32 gCfTPlayClockPrevSeconds;
f32 gCfTPlayClockRemainder;
u8 visionSharedStateFlags;
u32 gCfTClockDisplayFrame;
CfFrameTimer gCfTFrameTimer;
f32 gCfTPlayRate = 1.0f;
u16 gCfTCalendarDay = 1;
u16 gCfTCalendarYear = 1;
u16 gCfTFrameCounter[4] = {1, 0, 0, 0};
u16 gCfTFallbackHourTable[6] = {6, 12, 18, 0, 0, 0};
u16 gCfTFallbackMinuteTable[6] = {30, 30, 30, 30, 0, 0};

float CfT_PlayRateGet() { return gCfTPlayRate; }

void func_80069EA8(int param) {
    if (param != 0) {
        unsigned char val = visionSharedStateFlags;
        float rate = 1.2f;
        val |= 0x02;
        visionSharedStateFlags = val;
        gCfTPlayRate = rate;
    } else {
        unsigned char val = visionSharedStateFlags;
        float rate = 1.0f;
        val &= 0x02;
        visionSharedStateFlags = val;
        gCfTPlayRate = rate;
    }
}

bool CfT_IsTvPal() { return CDeviceVI::isTvFormatPal(); }

// Returns the play time, converting the u16 frame counter through the
// shared float state (seconds vs frame-count split). The (float) cast of the
// u16 emits the retail 2^52 double-magic conversion (fsubs, not fsub).
float CfT_PlayTimeGet() {
    if (gCfTPlayClockSeconds < gCfTPlayClockPrevSeconds) {
        return gCfTPlayRate * (float)gCfTFrameCounter[0];
    }
    return gCfTPlayClockSeconds - gCfTPlayClockPrevSeconds;
}

// Per-frame play-clock update: refresh the frame-delta scalar from the bdat
// flag, advance the shared clock by the u16 frame counter (Kahan-style
// residual kept in gCfTPlayClockRemainder), then roll the elapsed-time counters once
// the clock passes the display threshold.
void CfT_PlayClockUpdate() {
    if (CfRes_getScene()) {
        // Retail reuses the flag call's r3 as the scene-pointer argument.
        gCfTPlayRate = CfRes_getScene()->getFrameDelta();
    }
    int paused = visionSharedStateFlags & 1;
    float oldClock = gCfTPlayClockSeconds;
    gCfTPlayClockPrevSeconds = oldClock;
    if (!paused) {
        // Advance the clock by frames*rate, keeping a Kahan-style residual
        // (what the addition lost) in gCfTPlayClockRemainder. The u16 frame counter
        // converts through MWCC's inline 2^52 double-magic (unsigned path).
        float delta = gCfTPlayRate * (float)(u32)gCfTFrameCounter[0];
        float sum = gCfTPlayClockRemainder + delta;
        // Kahan update through the shared clock global; the residual keeps
        // what the addition lost.
        gCfTPlayClockSeconds = oldClock + sum;
        float error = gCfTPlayClockSeconds - oldClock;
        gCfTPlayClockRemainder = sum - error;
        oldClock = gCfTPlayClockSeconds;
    }
    if ((float)(double)oldClock >= 43200.0f) {
        // Elapsed-day / year counters roll over once the clock passes the
        // display threshold.
        if (++gCfTCalendarDay > 365) {
            gCfTCalendarDay = 1;
            if (++gCfTCalendarYear > 9999) {
                gCfTCalendarYear = 9999;
            }
        }
        // Discarded-calibration style wrap: keep only the fmod remainder,
        // reset the residual, store the residual constant first.
        float t = (float)fmod(gCfTPlayClockSeconds, 43200.0);
        gCfTPlayClockRemainder = 0.0f;
        gCfTPlayClockSeconds = t;
    }
}

void CfT_PlayClockReset(float v) {
    float c = 0.0f;
    gCfTPlayClockSeconds = v;
    gCfTPlayClockPrevSeconds = v;
    gCfTPlayClockRemainder = c;
}

// Set the play clock to hour:minute (clock units: 1800 per hour, 30 per
// minute), remembering the previous value; the seconds argument is unused.
// First reports the current time as truncated u16 hour/minute.
void CfT_SetPlayClock(u32 hour, u32 minute, u32 second) {
    int y, x;
    x = (int)(float)fmod(gCfTPlayClockSeconds / 1800.0f, 24.0);
    y = (int)(float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
    // Discarded fmod: retail still performs the call.
    fmod(gCfTPlayClockSeconds, 43200.0);
    CfT_SelectDisplayMode((u16)x, (u16)y);
    gCfTPlayClockPrevSeconds = gCfTPlayClockSeconds;
    gCfTPlayClockSeconds = 1800.0f * (float)hour + 30.0f * (float)minute;
    gCfTPlayClockRemainder = 0.0f;
}

// Set the clock hour, keeping the current minute (with its fraction).
void CfT_SetPlayClockHour(u32 hour) {
    float minute = (float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
    gCfTPlayClockSeconds = 1800.0f * (float)hour + 30.0f * minute;
    gCfTPlayClockRemainder = 0.0f;
}

// Set the clock minute. The term kept in the hour slot is computed with the
// minute formula (/30 mod 60), exactly as retail does.
void CfT_SetPlayClockMinute(u32 minute) {
    u16 kept = (int)(float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
    gCfTPlayClockSeconds = 1800.0f * (float)kept + 30.0f * (float)minute;
    gCfTPlayClockRemainder = 0.0f;
}

// Current clock as hour (mod 24) and minute (mod 60); returns the second of
// the day (the clock runs at 0.5 units per second).
u16 CfT_GetPlayClock(u16* hour, u16* minute) {
    *hour = (u16)(int)(float)fmod(gCfTPlayClockSeconds / 1800.0f, 24.0);
    *minute = (u16)(int)(float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
    return (u16)(int)(2.0f * (float)fmod(gCfTPlayClockSeconds, 43200.0));
}

// True during daytime: the current hour is in [6,17] (u16 wrap-around range
// check).
bool CfT_FrameInWindow() {
    int frame = (int)(float)fmod(gCfTPlayClockSeconds / 1800.0f, 24.0);
    bool result = false;
    // +0x10000 before -6 keeps MWCC from folding the offset into one addi
    // (0x10000 does not fit addi), matching retail's addis+subi pair.
    if ((u16)(frame + 0x10000 - 6) <= 11) {
        result = 1;
    }
    return result;
}

// Play-time -> frame conversions: fmod the shared second counter against a
// rate constant, round to int (frames).
int CfT_FrameCountA() {
    return (int)(float)fmod(gCfTPlayClockSeconds / 1800.0f, 24.0);
}

int CfT_FrameCountB() {
    return (int)(float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
}

int CfT_FrameCountC() {
    return (int)(2.0f * (float)fmod(gCfTPlayClockSeconds, 30.0));
}

extern "C" void CfT_FrameCounterStore(int val) { gCfTFrameCounter[0] = val; }

u32 CfT_FrameCounterLoad() { return gCfTFrameCounter[0]; }

// Resolve the current clock time from the bdat table: the column names for
// the given mode are picked from the string table, the cells read back as
// bytes (minutes*60 + seconds). Falls back to the static u16 tables when the
// bdat file or the column is unavailable.
int CfT_GetClockTimeByMode(int mode) {
    Bdat_GetTable_AA34();
    u32 bdat = cf::CfGameManager::getGlobalPtr640A8();
    int row = (int)cf::CfGameManager::getGlobalWord64184Dup();
    const char* pSec;
    const char* pMin;
    if (bdat != 0) {
        pMin = 0;
        pSec = 0;
        if (mode == 1) {
            pMin = "morning_h";
            pSec = "morning_m";
        } else if (mode == 2) {
            pMin = "daytime_h";
            pSec = "daytime_m";
        } else if (mode == 3) {
            pMin = "evening_h";
            pSec = "evening_m";
        } else if (mode == 4) {
            pMin = "night_h";
            pSec = "night_m";
        }
        if (pMin != 0) {
            // The bdat cell word is left-justified: a u8 column value is the
            // word's leading byte, read back through the union.
            BdatValue vMin = getBdatStringColumnValue((void*)bdat, pMin, row);
            BdatValue vSec = getBdatStringColumnValue((void*)bdat, pSec, row);
            return vMin.b * 60 + vSec.b;
        }
    }
    return gCfTFallbackHourTable[mode] * 60 + gCfTFallbackMinuteTable[mode];
}

// Select the play-time display mode for the given minute-of-day `target`
// (b + a*60). Fetches the four bdat start times start[1..4] (1-based by
// mode), pairs each with the next mode's start end[i] (mode 4 wraps to 1),
// and returns the first mode whose [start, end) minute window holds the
// target; a window whose end is before its start wraps past the 0x5A0-minute
// day. Falls back to mode 4.
int CfT_SelectDisplayMode(u16 a, u16 b) {
    u16 target = b + a * 60;
    // Retail frame (0x40) reserves 10-entry tables; only [1..4] are used.
    u16 start[10];
    u16 end[10];
    int i;
    for (i = 1; i <= 4; i++) {
        start[i] = (u16)CfT_GetClockTimeByMode(i);
    }
    for (i = 1; i <= 4; i++) {
        int next = i + 1;
        if (next >= 5) next = 1;
        end[i] = start[next];
    }
    for (i = 1; i <= 4; i++) {
        if (end[i] < start[i]) {
            if (target < (u16)(end[i] + 0x5a0) || (target >= start[i] && target < 0x5a0)) return i;
        } else {
            if (target >= start[i] && target < end[i]) return i;
        }
    }
    return 4;
}

// Truncated frame counts of the two play-time rates, passed to the
// file-event entry matcher as u16 pairs. The intermediate fmod against
// the 43200.0 period is a discarded calibration call kept for side effects.
int CfT_DispatchFrameCounts() {
    int a = (int)(float)fmod(gCfTPlayClockSeconds / 1800.0f, 24.0);
    int b = (int)(float)fmod(gCfTPlayClockSeconds / 30.0f, 60.0);
    fmod(gCfTPlayClockSeconds, 43200.0);
    return CfT_SelectDisplayMode((u16)a, (u16)b);
}

// Advance the file-event frame timer (60 Hz sub-second / second / minute
// fields) once the PAL/NTSC frame-count gate is reached. The timer is stored
// back to the global after each carry stage, mirroring the retail stores.
void CfT_AdvanceFrameTimer() {
    gCfTClockDisplayFrame++;
    int pal = CDeviceVI::isTvFormatPal();
    if (gCfTClockDisplayFrame >= (pal ? 25 : 30)) {
        gCfTClockDisplayFrame = 0;
        CfFrameTimer t;
        t.raw = gCfTFrameTimer.raw;
        t.subsec++;
        gCfTFrameTimer.raw = t.raw;
        if (t.subsec >= 60) {
            t.subsec = 0;
            t.sec++;
            gCfTFrameTimer.raw = t.raw;
            if (t.sec >= 60) {
                t.sec = 0;
                gCfTFrameTimer.raw = t.raw;
                if (t.min < 9999) {
                    t.min++;
                    gCfTFrameTimer.raw = t.raw;
                }
            }
        }
    }
}

// Read-only getter for the file event frame timer.
u32 CfT_FrameTimerGet() {
    return gCfTFrameTimer.raw;
}

void CfT_FrameTimerSet(u32* value) {
    gCfTFrameTimer.raw = *value;
}

// Reset the file-event state: clear the shared counters/flags and restart the
// frame timer with only the minute counter preserved.
void CfT_ResetEventState() {
    CfFrameTimer timer;
    timer.raw = gCfTFrameTimer.raw;
    gCfTEventFrameCounter = 0;
    gCfTPlayClockSeconds = 0.0f;
    gCfTPlayClockPrevSeconds = 0.0f;
    gCfTPlayClockRemainder = 0.0f;
    gCfTCalendarDay = 1;
    gCfTCalendarYear = 1;
    visionSharedStateFlags = 0;
    timer.min = 0;
    timer.subsec = 0;
    timer.sec = 0;
    gCfTFrameTimer.raw = timer.raw;
    gCfTClockDisplayFrame = 0;
}
