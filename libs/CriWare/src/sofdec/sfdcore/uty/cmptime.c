#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

s32 UTY_CmpTime(s32 a, s32 b, s32 c, s32 d) {
    s64 ad = (s64)a * (s64)d;
    s64 cb = (s64)c * (s64)b;
    return ad <= cb ? 1 : 0;
}
