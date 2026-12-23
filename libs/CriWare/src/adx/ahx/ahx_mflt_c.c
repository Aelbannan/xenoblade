// AHX synthesis filter bank: matrixing, 32 levels to 64 values.
// libs/CriWare/src/adx/ahx/ahx_mflt_c.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/ahx/ahx_sbf.h"

/* Rows 0-15 of the cosine table give out[0..15] and, negated, out[32..17]; rows 33-47 give
 * out[33..47] and out[63..49]; out[16] and out[48] need no multiplication. */
void ahxsbf_mult_flt_ex(f32* a, f32* b, f32* out) {
    f32* fwd;
    f32* b0;
    f32* rev;
    f32* fwd2;
    f32* rev2;
    f32* pa;
    f32 sum;
    s32 i;

    fwd = rev = out;
    b0 = b;
    fwd2 = rev2 = out;
    rev += 32;
    fwd2 += 33;
    rev2 += 63;

    i = 16;
    do {
        pa = a;
        sum = *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        *fwd++ = sum;
        *rev-- = -sum;
    } while (--i != 0);

    b = b0 + 33 * 32;
    out[16] = 0.0f;

    i = 15;
    do {
        pa = a;
        sum = *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        sum += *pa++ * *b++;
        *fwd2++ = sum;
        *rev2-- = sum;
    } while (--i != 0);

    pa = a;
    sum = *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    sum += *pa++;
    out[48] = -sum;
}
