#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

s32 UTY_MulDiv(s32 a, s32 b, s32 c) {
    if (c == 0) {
        return ((a ^ b) >= 0) ? 0x7FFFFFFF : (int)0x80000000;
    }
    return (int)((s64)a * (s64)b / c);
}
