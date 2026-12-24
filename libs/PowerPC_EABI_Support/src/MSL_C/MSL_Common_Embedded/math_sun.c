#include "PowerPC_EABI_Support/MSL_C/MSL_Common_Embedded/Math/fdlibm.h"

double scalbn(double x, int y) {
    int exp;

    double frac = frexp(x, &exp);
    exp += y;
    return ldexp(frac, exp);
}
