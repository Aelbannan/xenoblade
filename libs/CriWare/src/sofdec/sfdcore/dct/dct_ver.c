// CriWare DCT library: version (dct_ver.c).

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/dct/dct.h"

/* name-guess: the error function of the library and its first argument */
DctErrFn dct_err_func = NULL;
void* dct_err_obj = NULL;
char* dct_ver_str_table[2] = {NULL}; // [0] is the version text, [1] is never written

char* DCT_GetVerStr(void) {
    return dct_ver_str_table[0] = "\nCRI DCT/WII Ver.2.037 Build:Oct 28 2009 11:37:52\n\0"
                                  "Append: MW4302 WII30Jul2008Patch04\n";
}

// name-guess
void DCT_SetErrFunc(DctErrFn func, void* obj) {
    dct_err_func = func;
    dct_err_obj = obj;
}
