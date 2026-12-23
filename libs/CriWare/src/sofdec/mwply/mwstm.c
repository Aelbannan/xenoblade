// Reading of movie files through ADXSTM.
// libs/CriWare/src/sofdec/mwply/mwstm.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

s32 MWSTM_SetTrSct(void) { return 0; }

s32 MWSTM_IsFsStatErr(ADXSTM* stm) { return ADXSTM_GetStat(stm) == ADXSTM_STAT_ERR; }

void MWSTM_SetFlowLimit(ADXSTM* stm, s32 min, s32 max) {
    if (stm != NULL) {
        ADXSTM_SetBufSize(stm, min, max);
    }
}

s32 MWSTM_GetReadFlg(ADXSTM* stm) { return ADXSTM_IsOpenedFile(stm); }

ADXSTM* MWSTM_Create(SJ sj) { return ADXSTM_Create(sj, 0); }

void MWSTM_Destroy(ADXSTM* stm) { ADXSTM_Destroy(stm); }

void MWSTM_SetFileRange(ADXSTM* stm, const char* fname, void* dir, s32 ofst, s32 nsct) {
    ADXSTM_ReleaseFileNw(stm);
    ADXSTM_BindFileNw(stm, fname, dir, ofst, (s64)nsct << 11);
    ADXSTM_SetEos(stm, nsct);
}

s32 MWSTM_ReqStart(ADXSTM* stm) { return ADXSTM_Start(stm); }

void MWSTM_ReqStop(ADXSTM* stm) {
    ADXSTM_StopNw(stm);
    ADXSTM_ReleaseFileNw(stm);
}

s32 MWSTM_GetStat(ADXSTM* stm) { return ADXSTM_GetStat(stm); }
