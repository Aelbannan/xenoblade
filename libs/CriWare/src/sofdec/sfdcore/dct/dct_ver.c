// Auto-scaffolded catalog TU for CriWare/src/sofdec/sfdcore/dct/dct_ver
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
__attribute__((aligned(4))) u32 dct_version_word0;
__attribute__((aligned(4))) u32 dct_ver_second_word;
// Two 4-byte slots (symbols.txt size 0x8 data:4byte): [0] is the version
// string pointer, [1] is zero. Plain align(4) so MWCC keeps retail's
// declaration order (DC8, DCC, DD0); an aligned(8) here would sort DD0
// first and shrink the section to 0xC.
void* dct_ver_str_table[2];


char* DCT_GetVerStr(void) {
    return dct_ver_str_table[0] = "\nCRI DCT/WII Ver.2.037 Build:Oct 28 2009 11:37:52\n\0"
                                  "Append: MW4302 WII30Jul2008Patch04\n";
}

void fn_803BDF3C(u32 a, u32 b) {
    dct_version_word0 = a;
    dct_ver_second_word = b;
}
