// Sub streams ("SST") of a player: sound decoded next to the one of SFD.
// libs/CriWare/src/sofdec/mwply/mwsfdsst.c

#include <types.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

#define MWSFSST_AUDIO_ID 0xC0

/* The modules in use, by MwsfSstHn.type */
typedef struct MwsfSstMng {
    const MwsfSstIf* sif;   /* 0x00 */
    s32 refCnt;             /* 0x04 */
} MwsfSstMng;               /* 0x08 */

__declspec(align(8)) MwsfSstMng mwsstmng[2];

static inline s32 mwsfsst_IsActive(const MwsfSstIf* sif, const MwsfSstHn* sst) {
    if (sif == NULL) return 0;
    if (sst->state != 1) return 0;
    return sst->hn != NULL;
}

/* Take the sound of another channel */
void MWSFD_SetSstCh(MWSFDPLY* self, s32 idx, s32 ch) {
    MwsfSstHn* sst = &self->sst[idx];
    SJ sj = sst->sj;
    s32 oldCh = sst->ch;

    if (sst->outCh != -1) {
        SFD_SetElementOutSj(self->sfd, oldCh + MWSFSST_AUDIO_ID, NULL, NULL, NULL);
        sst->outCh = -1;
    }
    if (sst->enable == 1) {
        SFD_SetElementOutSj(self->sfd, ch + MWSFSST_AUDIO_ID, sj, NULL, NULL);
        sst->outCh = ch;
    }
    sst->ch = ch;
}

/* Take no sound any more */
void MWSFD_DetachSstCh(MWSFDPLY* self, s32 idx) { /* name-guess */
    MwsfSstHn* sst = &self->sst[idx];
    s32 ch = sst->ch;

    if (sst->outCh != -1) {
        SFD_SetElementOutSj(self->sfd, ch + MWSFSST_AUDIO_ID, NULL, NULL, NULL);
        sst->outCh = -1;
    }
}

void* mwPlyGetSstCoreHnByIdx(MWSFDPLY* self, s32 idx) { return self->sst[idx].hn; }

void MWSST_StartSj(MwsfSstHn* sst) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        const MwsfSstIf* sif = sst->sif;
        void* hn = sst->hn;
        SJ sj = sst->sj;

        if (sif != NULL && sif->StartSj != NULL) {
            sif->StartSj(hn, sj);
        }
    }
}

void MWSST_Stop(MwsfSstHn* sst) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        void* hn = sst->hn;
        const MwsfSstIf* sif = sst->sif;

        if (hn != NULL && sif != NULL && sif->Stop != NULL) {
            sif->Stop(hn);
        }
    }
}

s32 MWSST_GetStat(MwsfSstHn* sst) {
    s32 stat = 0;
    const MwsfSstIf* sif;
    void* hn;

    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) != 1) return 0;
    sif = sst->sif;
    hn = sst->hn;
    if (sif != NULL && sif->GetStat != NULL) {
        stat = sif->GetStat(hn);
    }
    return stat;
}

/* The callers pass the pause switch, the function name is a guess */
void MWSST_GetTime(MwsfSstHn* sst, s32 sw) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        const MwsfSstIf* sif = sst->sif;
        void* hn = sst->hn;

        if (sif != NULL && sif->Pause != NULL) {
            sif->Pause(hn, sw);
        }
    }
}

void MWSST_SetOutVol(MwsfSstHn* sst, s32 vol) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        const MwsfSstIf* sif = sst->sif;
        void* hn = sst->hn;

        if (sif != NULL && sif->SetOutVol != NULL) {
            sif->SetOutVol(hn, vol);
        }
    }
}

s32 MWSST_GetOutVol(MwsfSstHn* sst) {
    s32 vol = 0;
    const MwsfSstIf* sif;
    void* hn;

    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) != 1) return 0;
    sif = sst->sif;
    hn = sst->hn;
    if (sif != NULL && sif->GetOutVol != NULL) {
        vol = sif->GetOutVol(hn);
    }
    return vol;
}

void MWSST_SetLnkSw(MwsfSstHn* sst, s32 sw) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        const MwsfSstIf* sif = sst->sif;
        void* hn = sst->hn;

        if (sif != NULL && sif->SetLnkSw != NULL) {
            sif->SetLnkSw(hn, sw);
        }
    }
}

/* Called for a playing or prepared player whose supply has ended; the
 * function name is a guess */
void MWSST_Create(MwsfSstHn* sst) {
    if (mwsfsst_IsActive(mwsstmng[sst->type].sif, sst) == 1) {
        const MwsfSstIf* sif = sst->sif;
        void* hn = sst->hn;

        if (sif != NULL && sif->field_0x34 != NULL) {
            sif->field_0x34(hn);
        }
    }
}

void MWSST_Reset(MWSFDPLY* self, s32 idx) {
    MwsfSstHn* sst = &self->sst[idx];
    SJ sj = sst->sj;
    const MwsfSstIf* mng = mwsstmng[sst->type].sif;

    if (mwsfsst_IsActive(mng, sst) == 1) {
        if (mwsfsst_IsActive(mng, sst) == 1) {
            void* hn = sst->hn;
            const MwsfSstIf* sif = sst->sif;

            if (hn != NULL && sif != NULL && sif->Stop != NULL) {
                sif->Stop(hn);
            }
        }
        sj->vtbl->Reset(sj);
    }
}

void MWSST_Destroy(MwsfSstHn* sst) {
    MwsfSstMng* mng = &mwsstmng[sst->type];

    if (mwsfsst_IsActive(mng->sif, sst) == 1) {
        void* hn = sst->hn;
        SJ sj = sst->sj;

        if (hn != NULL) {
            const MwsfSstIf* sif;
            const MwsfSstIf* sif2;

            MWSFSVM_GotoIdleBorder();
            MWSST_Stop(sst);
            sst->state = 0;
            sif = mng->sif;
            if (hn != NULL && sif != NULL && sif->Destroy != NULL) {
                sif->Destroy(hn);
            }
            sj->vtbl->Destroy(sj);
            sst->hn = NULL;
            sif2 = mng->sif;
            if (sif2 != NULL && mng->refCnt != 0) {
                mng->refCnt--;
                if (mng->refCnt == 0 && sif2->Finish != NULL) {
                    sif2->Finish(sif2);
                }
            }
        }
    }
}
