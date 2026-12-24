// adx_sfa.c - SFA init counter

#include <types.h>

u32 sfa_init_cnt;

void SFA_Init(void) {
    sfa_init_cnt++;
}

void SFA_Finish(void) {
    sfa_init_cnt--;
}
