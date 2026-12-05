// CRI sofdec software timer utilities (uty_tmr).
//
// Global timer state lives in one .bss block:
//   the init counter (number of UTY_InitTmr calls),
//   the id the timer was last armed with (-1 = none), and
//   the { active flag, tick unit } pair.
// Once armed, UTY_GetTmr returns the raw PPC time base value.

#include <harness_catalog.h>
#include <revolution/os/OSHardware.h>

// name-guess: JP keeps this 8-byte, 8-aligned string as a local label
// (lbl_80520838); it is the only config key read by this TU.
__attribute__((aligned(8))) const char sTmrConfigKey[8] = "TMR_CH";
extern s32 CRICFG_Read(const char* key, s32* out);

// JP map names. Retail re-reads utytmr_init_cnt after every store, so it is
// volatile.
volatile s32 utytmr_init_cnt;
s32 utytmr_ch;
u64 utytmr_unit;

void UTY_InitTmr(s32 newId) {
    s32 val;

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

u64 __mftb(void);

u64 UTY_GetTmr(void) {
    // Raw time base while the timer is armed; 0 otherwise.
    if (utytmr_init_cnt <= 0 || utytmr_ch == -1) {
        return 0;
    }
    return __mftb();
}

s32 UTY_IsTmrVoid(s32 idx) {
    // Timer idle when the {active, unit} pair as a u64 is 0 or 1.
    u64 val = utytmr_unit;
    return val <= 1 ? 1 : 0;
}

u64 UTY_GetTmrUnit(void) {
    return utytmr_unit;
}
