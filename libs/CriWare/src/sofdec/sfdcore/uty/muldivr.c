#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

s64 UTY_MulDivRound64(s64 a, s64 b, s64 c) {
    if (c == 0) {
        if ((a ^ b) >= 0)
            return 0x7FFFFFFFFFFFFFFFLL;
        return 0x8000000000000000LL;
    }
    s32 sign = 1;
    if (a < 0) {
        a = -a;
        sign = -sign;
    }
    if (b < 0) {
        b = -b;
        sign = -sign;
    }
    if (c < 0) {
        c = -c;
        sign = -sign;
    }
    s64 n = (a * b + (c / 2)) / c;
    if (sign < 0) n = -n;
    return n;
}