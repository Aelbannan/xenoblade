#ifndef _MSL_COMMON_ARITH_H
#define _MSL_COMMON_ARITH_H

#include <types.h>
#include "PowerPC_EABI_Support/MSL_C/MSL_Common/ansi_parms.h"

typedef struct {
    int quot; /* quotient */
    int rem;  /* remainder */
} div_t;

int abs(int __x) _MSL_CANT_THROW;
long labs(long __x) _MSL_CANT_THROW;
div_t div(s32 __numer, s32 __denom) _MSL_CANT_THROW;

#endif
