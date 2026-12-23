// CriWare ADX Wii RNA error handler.

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/wiirna/rna_err.h"

RnaErrFunc rnaerr_func;
void* rnaerr_obj;
char rnaerr_msg[0x100];

void RNAERR_EntryErrFunc(RnaErrFunc func, void* obj) {
    rnaerr_func = func;
    rnaerr_obj = obj;
}

void RNAERR_CallErrFunc(const char* msg) {
    strncpy(rnaerr_msg, msg, sizeof(rnaerr_msg) - 1);
    if (rnaerr_func != NULL) {
        rnaerr_func(rnaerr_obj, rnaerr_msg);
    }
}
