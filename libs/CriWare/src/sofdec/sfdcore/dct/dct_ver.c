// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/dct/dct_ver
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

u32 dct_version_word0 = 0;
u32 dct_ver_second_word = 0;
void* dct_ver_str_table[2] = {NULL}; // [0] is the version text, [1] is never written

char* DCT_GetVerStr(void) {
    return dct_ver_str_table[0] = "\nCRI DCT/WII Ver.2.037 Build:Oct 28 2009 11:37:52\n\0"
                                  "Append: MW4302 WII30Jul2008Patch04\n";
}

void fn_803BDF3C(u32 a, u32 b) {
    dct_version_word0 = a;
    dct_ver_second_word = b;
}
