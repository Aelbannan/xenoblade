// CriWare DCT library: exact transform in double precision (dct_ac.c).

#include <types.h>
#include <math.h>
#include "libs/CriWare/src/sofdec/sfdcore/dct/dct.h"

static char *dctac_version_dummy;  /* version string, only kept */
static double dctac_i_const[8][8];  /* basis of the inverse transform */
static double dctac_f_const[8][8];  /* basis of the forward transform */

/* Initialize DCT coefficient tables: tbl[i][j] = C(i) * cos(pi/8 * i * (j + 0.5)). */
void DCT_AcInit(void) {
    double scale;
    double v;
    int i, j;

    dctac_version_dummy = DCT_GetVerStr();

    for (i = 0; i < 8; i++) {
        if (i == 0)
            scale = 0.3535533905932738;
        else
            scale = 0.5;
        for (j = 0; j < 8; j++) {
            v = scale * cos(0.39269908169872414 * i * (0.5 + j));
            dctac_i_const[i][j] = v;
            dctac_f_const[j][i] = v;
        }
    }
}

static void dct_ac_idct_sub(const double *in, double *out, double (*c)[8]);

/* 2D IDCT: transform 8x8 freq block (in) to spatial block (out). */
void DCT_AcIdctDouble(const double *in, double *out) {
    dct_ac_idct_sub(in, out, dctac_i_const);
}

static void dct_ac_idct_sub(const double *in, double *out, double (*c)[8]) {
    int i, j, k;
    double s;
    double tmp[64];

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            s = 0.0;
            for (k = 0; k < 8; k++)
                s += c[k][j] * in[i * 8 + k];
            tmp[i * 8 + j] = s;
        }
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            s = 0.0;
            for (k = 0; k < 8; k++)
                s += c[k][j] * tmp[k * 8 + i];
            out[j * 8 + i] = s;
        }
    }
}
