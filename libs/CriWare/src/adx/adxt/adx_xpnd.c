// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_xpnd
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"
#include "libs/CriWare/src/adx/adxt/adx_xpnd.h"


ADXPD adxpd_obj[16];
u32 adxpd_internal_error;
void ADXPD_Init(void) {
    memset(adxpd_obj, 0, sizeof(adxpd_obj));
}

ADXPD* ADXPD_Create(void) {
    ADXPD* p = adxpd_obj;
    s32 count = 0;

    while (count < 16) {
        if (p->inUse == 0)
            break;
        p++;
        count++;
    }
    if (count == 16)
        return NULL;
    {
        ADXPD* slot = &adxpd_obj[count];
        memset(slot, 0, sizeof(*slot));
        slot->inUse = 1;
        slot->index = count;
        slot->field_0x08 = 0;
        slot->stat = 0;
        ADX_GetCoefficient(500, 44100, &slot->coef[0], &slot->coef[1]);
        memset(slot->dly, 0, sizeof(slot->dly));
        return slot;
    }
}

void ADXPD_SetCoef(ADXPD* self, s32 sfreq, s16 cutoff) {
    ADX_GetCoefficient(cutoff, sfreq, &self->coef[0], &self->coef[1]);
}

void ADXPD_SetDly(ADXPD* self, s16* dly1, s16* dly2) {
    self->dly[0][0] = dly1[0];
    self->dly[0][1] = dly2[0];
    self->dly[1][0] = dly1[1];
    self->dly[1][1] = dly2[1];
}

void ADXPD_GetDly(ADXPD* self, s16* dly1, s16* dly2) {
    dly1[0] = self->dly[0][0];
    dly2[0] = self->dly[0][1];
    dly1[1] = self->dly[1][0];
    dly2[1] = self->dly[1][1];
}

void ADXPD_SetExtPrm(ADXPD* self, s16 k0, s16 km, s16 ka) {
    self->extPrm[0] = k0;
    self->extPrm[1] = km;
    self->extPrm[2] = ka;
}

void ADXPD_GetExtPrm(ADXPD* self, s16* k0, s16* km, s16* ka) {
    *k0 = self->extPrm[0];
    *km = self->extPrm[1];
    *ka = self->extPrm[2];
}

void ADXPD_Destroy(ADXPD* self) {
    if (self == NULL) return;
    self->inUse = 0;
    memset(self, 0, sizeof(*self));
}

s32 ADXPD_GetStat(ADXPD* self) { return self->stat; }

s32 ADXPD_EntryMono(ADXPD* self, const u8* data, s32 nblk, s16* out1, s16* out2) {
    if (self->stat == 0) {
        self->mode = 1;
        self->in = data;
        self->blkNum = nblk;
        self->out1 = out1;
        self->out2 = out2;
        return 1;
    }
    return 0;
}

s32 ADXPD_EntrySte(ADXPD* self, const u8* data, s32 nblk, s16* out1, s16* out2) {
    if (self->stat == 0) {
        self->mode = 2;
        self->in = data;
        self->blkNum = nblk;
        self->out1 = out1;
        self->out2 = out2;
        return 1;
    }
    return 0;
}

s32 ADXPD_EntryPl2(ADXPD* self, const u8* data, s32 nblk, s16* out1, s16* out2) {
    if (self->stat == 0) {
        self->mode = 1;
        self->in = data;
        self->blkNum = nblk;
        self->out1 = out1;
        self->out2 = out2;
        return 1;
    }
    return 0;
}

void ADXPD_Start(ADXPD* self) {
    if (self->stat != 0) return;
    self->numBlk = 0;
    self->stat = 1;
}

void ADXPD_Stop(ADXPD* self) {
    self->stat = 0;
    memset(self->dly, 0, sizeof(self->dly));
}

void ADXPD_Reset(ADXPD* self) {
    if (self->stat == 3) {
        self->stat = 0;
    }
}

s32 ADXPD_GetNumBlk(ADXPD* self) { return self->numBlk; }

void ADXPD_ExecHndl(ADXPD* self) {
    if (self->stat == 1) {
        self->stat = 2;
    }
    if (self->stat == 2) {
        s32 r;
        s32 t;
        s32 sign;
        if (self->mode == 1) {
            s16 pitch = self->extPrm[2];
            r = ADX_DecodeMono4((s8*)self->in, self->blkNum,
                                self->out1, &self->dly[0][0],
                                self->coef[0], self->coef[1],
                                &self->extPrm[0], self->extPrm[1],
                                pitch);
            self->numBlk = r;
        } else {
            r = ADX_DecodeSte4((s8*)self->in, self->blkNum,
                               self->out1, &self->dly[0][0],
                               self->out2, &self->dly[1][0],
                               self->coef[0], self->coef[1],
                               &self->extPrm[0], self->extPrm[1],
                               self->extPrm[2]);
            sign = (r >> 31) & 1;
            t = (r & 1) ^ sign;
            self->numBlk = r;
            if (t - sign == 1) {
                adxpd_internal_error = 1;
            }
        }
        self->stat = 3;
    }
}
