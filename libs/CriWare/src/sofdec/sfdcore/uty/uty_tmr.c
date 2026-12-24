// CRI sofdec software timer utilities (uty_tmr).
//
// Global timer state lives in one .bss block:
//   the init counter (number of UTY_InitTmr calls),
//   the id the timer was last armed with (-1 = none), and
//   the { active flag, tick unit } pair.
// Once armed, UTY_GetTmr returns the raw PPC time base value.

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"
#include <revolution/os/OSHardware.h>
#include <revolution/OS/OSTime.h>
#include "libs/CriWare/src/adx/cricfg/cfg_lib.h"

// name-guess
__attribute__((aligned(8))) const char sTmrConfigKey[8] = "TMR_CH";

// Names from the JP map.
volatile s32 utytmr_init_cnt;
s32 utytmr_ch;
u64 utytmr_unit;

void UTY_InitTmr(s32 newId) {
    int val;

    // Allow a config override of the armed id.
    if (CRICFG_Read(sTmrConfigKey, &val) == 0) {
        newId = val;
    }

    utytmr_init_cnt++;
    // Only (re)arm once for a given id.
    if (utytmr_init_cnt > 1 && utytmr_ch == newId) {
        return;
    }

    utytmr_ch = newId;
    if (newId == -1) {
        // Uninitialised id: tick unit = 1, timer not running.
        utytmr_unit = 1;
    } else {
        // Otherwise tick unit = bus clock / 4, timer running.
        utytmr_unit = OS_BUS_CLOCK_SPEED >> 2;
    }
}

void UTY_FinishTmr(void) {
    utytmr_init_cnt--;
    if (utytmr_init_cnt == 0) {
        // Last user gone; the release build does nothing here.
    }
    if (utytmr_init_cnt < 0) {
        utytmr_init_cnt = 0;
    }
}

// Raw time base while the timer is armed; 0 otherwise.
//
// PLAN 17.6 "original-asm SDK/middleware": retail inlines a mftbu/mftb/mftbu
// retry loop. No MWCC intrinsic or C form emits mftb, and the cr1 compares
// around it are what MWCC does in a function that holds inline asm.
u64 UTY_GetTmr(void) {
#ifdef __MWERKS__
    register u32 hi;
    register u32 lo;
    register u32 check;

    if (utytmr_init_cnt <= 0 || utytmr_ch == -1) {
        return 0;
    }
    asm {
    retry:
        mftbu hi
        mftb lo
        mftbu check
        cmpw check, hi
        bne retry
    }
    return ((u64)hi << 32) | lo;
#else
    if (utytmr_init_cnt <= 0 || utytmr_ch == -1) {
        return 0;
    }
    return OSGetTime();
#endif
}

s32 UTY_IsTmrVoid(void) {
    // Timer idle when the {active, unit} pair as a u64 is 0 or 1.
    u64 val = utytmr_unit;
    return val <= 1 ? 1 : 0;
}

u64 UTY_GetTmrUnit(void) {
    return utytmr_unit;
}
