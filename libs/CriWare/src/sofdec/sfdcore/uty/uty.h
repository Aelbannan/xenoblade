#ifndef CRIWARE_SOFDEC_UTY_H
#define CRIWARE_SOFDEC_UTY_H

#include <types.h>

/* Small functions all Sofdec libraries use */

/* memcpyd.c, memsetd.c: num counts words */
void UTY_MemcpyDword(volatile void* dst, const volatile void* src, u32 num);
void UTY_MemsetDword(void* dst, u32 val, u32 num);

/* mcp_not.c */
void MEM_Copy(void* dst, const void* src, u32 size);

/* cmptime.c, muldiv.c, muldivr.c */
s32 UTY_CmpTime(s32 time1, s32 unit1, s32 time2, s32 unit2);
s32 UTY_MulDiv(s32 a, s32 b, s32 c);           /* a * b / c */
s64 UTY_MulDivRound64(s64 a, s64 b, s64 c);    /* rounded */

/* uty_tmr.c */
void UTY_InitTmr(s32 ch);
void UTY_FinishTmr(void);
u64 UTY_GetTmr(void);                          /* 0 if the timer does not run */
u64 UTY_GetTmrUnit(void);                      /* ticks in a second */
s32 UTY_IsTmrVoid(void);

#endif
