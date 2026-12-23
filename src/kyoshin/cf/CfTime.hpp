#pragma once

#include <types.h>

// Play clock, calendar and frame timer (name-guess for the file). It was part of CfTFile.cpp:
// the data of that range has two string pools and a vtable ahead of plain globals, which two
// translation units give and one does not.
int CfT_SelectDisplayMode(u16 a, u16 b);
int CfT_GetClockTimeByMode(int mode);
void CfT_SetPlayClock(u32 hour, u32 minute, u32 second);
void CfT_SetPlayClockMinute(u32 minute);
void CfT_SetPlayClockHour(u32 hour);
float CfT_PlayTimeGet();
void CfT_PlayClockUpdate();
void CfT_PlayClockReset(float v);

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
float CfT_PlayRateGet();
void func_80069EA8(int param);
bool CfT_IsTvPal();
u16 CfT_GetPlayClock(u16* hour, u16* minute);
bool CfT_FrameInWindow();
int CfT_FrameCountA();
int CfT_FrameCountB();
int CfT_FrameCountC();
u32 CfT_FrameCounterLoad();
int CfT_DispatchFrameCounts();
void CfT_AdvanceFrameTimer();
u32 CfT_FrameTimerGet();
void CfT_FrameTimerSet(u32* value);
void CfT_ResetEventState();
extern "C" void CfT_FrameCounterStore(int val);
