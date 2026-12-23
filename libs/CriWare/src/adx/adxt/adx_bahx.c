// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_bahx
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

/* Opaque partner type of the AHX link layer (see ahx_link.c). */
typedef struct AHXSJD AHXSJD;

extern void (*ahxsetsjifunc)(AHXSJD*, SJ);
void ADXB_SetAhxInSj(ADXB* self, SJ sj) {
    AHXSJD* p = self->ahxsjd;
    if (p == NULL) return;
    ahxsetsjifunc(p, sj);
}

extern void (*ahxsetdecsmplfunc)(AHXSJD*, s32);
void ADXB_SetAhxDecSmpl(ADXB* self, s32 nsmpl) {
    AHXSJD* p = self->ahxsjd;
    if (p != NULL)
        ahxsetdecsmplfunc(p, nsmpl);
    self->ahxDecSmpl = nsmpl;
    int n = nsmpl / 96;
    self->ahxNumExec = n;
    if (n <= 0)
        self->ahxNumExec = 1;
}

extern void (*ahxexecfunc)(ADXB*);
void ADXB_ExecOneAhx(ADXB* self) {
    ahxexecfunc(self);
}

extern void (*ahxtermsupplyfunc)(AHXSJD*);
void ADXB_AhxTermSupply(ADXB* self) {
    AHXSJD* p = self->ahxsjd;
    if (p == NULL) return;
    ahxtermsupplyfunc(p);
}

/* .bss: reverse definition order reproduces the retail 0x10-byte block. */
void (*ahxexecfunc)(ADXB*);
void (*ahxtermsupplyfunc)(AHXSJD*);
void (*ahxsetdecsmplfunc)(AHXSJD*, s32);
void (*ahxsetsjifunc)(AHXSJD*, SJ);
