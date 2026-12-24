#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

void UTY_MemsetDword(void* dst, u32 val, u32 n) {
    u32* p = (u32*)dst + n;
    u32 cnt;
    
    cnt = (n & 0xF) + 1;
    while (--cnt) {
        *--p = val;
    }
    
    cnt = (n >> 4) + 1;
    while (--cnt) {
        p[-1] = val; p[-2] = val; p[-3] = val; p[-4] = val;
        p[-5] = val; p[-6] = val; p[-7] = val; p[-8] = val;
        p[-9] = val; p[-10] = val; p[-11] = val; p[-12] = val;
        p[-13] = val; p[-14] = val; p[-15] = val;
        p -= 16;
        p[0] = val;
    }
}
