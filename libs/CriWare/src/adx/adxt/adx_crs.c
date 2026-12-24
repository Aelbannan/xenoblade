// adx_crs.c - critical section of the ADXT library

#include <types.h>

s32 adxcrs_lvl = 0; /* name from the JP map */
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
