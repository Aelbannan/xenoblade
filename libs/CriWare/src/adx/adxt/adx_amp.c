// ADXAMP: amplitude analysis of the decoded samples.
// libs/CriWare/src/adx/adxt/adx_amp.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_amp.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"

void ADXAMP_Destroy(ADXAMP* amp) {
    if (amp == NULL) return;
    ADXCRS_Lock();
    memset(amp, 0, sizeof(ADXAMP));
    ADXCRS_Unlock();
}

void ADXAMP_Start(ADXAMP* amp) {
    s32 i;
    s32 len;
    SJ sj;
    SJCK ck;

    for (i = 0; i < amp->numChan; i++) {
        amp->field_0x14[i] = 0;
    }
    amp->field_0x2c = 0;
    for (i = 0; i < amp->numChan; i++) {
        sj = amp->inSj[i];
        sj->vtbl->Reset(sj);
        len = sj->vtbl->GetNumData(sj, SJ_FREE);
        sj->vtbl->GetChunk(sj, SJ_FREE, len, &ck);
        memset(ck.data, 0, ck.len);
        sj->vtbl->UngetChunk(sj, SJ_FREE, &ck);
    }
    for (i = 0; i < amp->numChan; i++) {
        sj = amp->outSj[i];
        sj->vtbl->Reset(sj);
        len = sj->vtbl->GetNumData(sj, SJ_FREE);
        sj->vtbl->GetChunk(sj, SJ_FREE, len, &ck);
        memset(ck.data, 0, ck.len);
        sj->vtbl->UngetChunk(sj, SJ_FREE, &ck);
    }
    amp->stat = 2;
}

void ADXAMP_Stop(ADXAMP* amp) { amp->stat = 0; }

void ADXAMP_SetSfreq(ADXAMP* amp, s32 sfreq) { amp->sfreq = sfreq; }
