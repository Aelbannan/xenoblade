#include "PowerPC_EABI_Support/MSL_C/MSL_Common/arith.h"

int abs(int x) {
    int mask = x >> 31;
    return (mask ^ x) - mask;
}

//labs
long labs(long x) {
    return x > 0 ? x : -x;
}
