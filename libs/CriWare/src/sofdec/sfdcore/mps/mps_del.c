#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/mps/mps_types.h"

/* Which MPEG system delimiter starts at buf, 0 for none.
 * 17.6 goto-gate: one test per code, with the returns behind the tests. */
s32 MPS_CheckDelim(const u8 *buf) {
    int v;
    if (buf[0] != 0) goto ret0;
    if (buf[1] != 0) goto ret0;
    if (buf[2] != 1) goto ret0;
    v = buf[3];
    if (v == 0xB9) goto retB9;
    if (v == 0xBA) goto retBA;
    if (v != 0xBB) goto checkBC;
    goto retBB;
retB9:
    return 0x00080000;
retBA:
    return 0x00010000;
retBB:
    return 0x00020000;
checkBC:
    if ((u32)v >= 0xBC) {
        return 0x00040000;
    }
ret0:
    return 0;
}
