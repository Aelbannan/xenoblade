// Link stream controller: error callback.
// libs/CriWare/src/adx/lsc/lsc_err.c

#include <harness_catalog.h>
#include <stdarg.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"

void CRICRW_Vsprintf(char* dst, s32 size, const char* fmt, va_list ap);

void (*lsc_err_func)(void* obj, const char* msg);
void* lsc_err_obj;
char lsc_err_msg[0x100];

void LSC_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj) {
    if (func == NULL) {
        lsc_err_func = NULL;
        lsc_err_obj = NULL;
    } else {
        lsc_err_func = func;
        lsc_err_obj = obj;
    }
}

void LSC_CallErrFunc_(const char* fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    CRICRW_Vsprintf(lsc_err_msg, sizeof(lsc_err_msg), fmt, ap);
    va_end(ap);
    if (lsc_err_func != NULL) {
        lsc_err_func(lsc_err_obj, lsc_err_msg);
    }
}
