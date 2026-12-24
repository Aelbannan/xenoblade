#include <math.h>

double fmod(double __x, double __y) {
    return __ieee754_fmod(__x, __y);
}
