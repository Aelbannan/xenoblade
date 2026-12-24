// adx_bahx.c - AHX part of the basic decoder

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"

void ADXB_SetAhxInSj(ADXB* self, SJ sj) {
    struct AHXSJD* p = self->ahxsjd;
    if (p == NULL) return;
    ahxsetsjifunc(p, sj);
}

void ADXB_SetAhxDecSmpl(ADXB* self, s32 nsmpl) {
    struct AHXSJD* p = self->ahxsjd;
    if (p != NULL)
        ahxsetdecsmplfunc(p, nsmpl);
    self->ahxDecSmpl = nsmpl;
    int n = nsmpl / 96;
    self->ahxNumExec = n;
    if (n <= 0)
        self->ahxNumExec = 1;
}

void ADXB_ExecOneAhx(ADXB* self) {
    ahxexecfunc(self);
}

void ADXB_AhxTermSupply(ADXB* self) {
    struct AHXSJD* p = self->ahxsjd;
    if (p == NULL) return;
    ahxtermsupplyfunc(p);
}

/* Entries of the AHX library, set by AHXLINK_Init() */
void (*ahxexecfunc)(ADXB*);
void (*ahxtermsupplyfunc)(struct AHXSJD*);
void (*ahxsetdecsmplfunc)(struct AHXSJD*, s32);
void (*ahxsetsjifunc)(struct AHXSJD*, SJ);
