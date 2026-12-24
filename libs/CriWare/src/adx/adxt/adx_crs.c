// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_crs
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

/* Ref-count + lock state live in the retail .bss slice at 0x805E6378;
 * JP symbols.txt names the first word adxcrs_lvl. */
s32 adxcrs_lvl = 0;
volatile s32 adxcrs_init_count = 0;

void ADXCRS_Init(void) {
    ++adxcrs_init_count;
    if (adxcrs_init_count == 1) {
        s32 *p = &adxcrs_lvl;
        *p = 0;
    }
}

void ADXCRS_Finish(void) {
    --adxcrs_init_count;
    if (adxcrs_init_count == 0) {
        s32 *p = &adxcrs_lvl;
        *p = 0;
    }
}

void ADXCRS_Lock(void) {
    SVM_Lock();
}

void ADXCRS_Unlock(void) {
    SVM_Unlock();
}

void ADXCRS_Enter() {}

void ADXCRS_Leave() {}
