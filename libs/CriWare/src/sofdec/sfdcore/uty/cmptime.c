#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/uty/uty.h"

s32 UTY_CmpTime(s32 time1, s32 unit1, s32 time2, s32 unit2) {
    s64 scaled1 = (s64)time1 * (s64)unit2;
    s64 scaled2 = (s64)time2 * (s64)unit1;
    return scaled1 <= scaled2 ? 1 : 0;
}
