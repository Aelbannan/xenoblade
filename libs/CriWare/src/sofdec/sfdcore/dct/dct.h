#ifndef CRIWARE_SOFDEC_DCT_H
#define CRIWARE_SOFDEC_DCT_H

#include <types.h>

/* Functions of the DCT library */

/* dct_ver.c */
char* DCT_GetVerStr(void);
typedef void (*DctErrFn)(void* obj, s32 err);
void DCT_SetErrFunc(DctErrFn func, void* obj); /* name-guess: sets the error function; nothing calls it */

/* dct_isr.c */
void DCT_IsrInit(void);
void DCT_IsrInitScaleTbl(s16* tbl);          /* s16[64] */
void DCT_IsrTrans(s16* coef, s32 last);      /* last: position of the last coefficient, < 0 if there are more */

/* dct_ac.c */
void DCT_AcInit(void);
void DCT_AcIdctDouble(const double* in, double* out);

#endif
