#ifndef CRIWARE_ADX_ERRS_H
#define CRIWARE_ADX_ERRS_H

#include <types.h>

/* adx_errs.c */
void ADXERR_Init(void);
void ADXERR_Finish(void);
void ADXERR_CallErrFunc1_(const char* msg);
void ADXERR_CallErrFunc2_(const char* msg1, const char* msg2);
void ADXERR_ItoA(s32 val, char* buf, s32 bufSize);
void ADXERR_ItoA2(s32 val1, s32 val2, char* buf, s32 bufSize);

#endif
