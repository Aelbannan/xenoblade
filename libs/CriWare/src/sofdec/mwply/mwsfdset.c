// Settings and state of a player.
// libs/CriWare/src/sofdec/mwply/mwsfdset.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

// Error texts of the file, most of them of functions the game does not link.
// mwPlyGetTime() only matches while it refers to an object with an explicit
// alignment (that turns the IR optimizer off for a function), so the texts
// cannot be literals yet.
typedef struct MWSFSET_MES {
    char e1122617[0x2D];
    char e6042001[0x2D];
    char e1122640[0x2B];
    char e1122639[0x2C];
    char e202232[0x2F];
    char e1122619[0x30];
    char e1122628[0x3F];
    char e1122616[0x2D];
    char e10911a[0x28];
    char e2080801[0x30];
    char e2080601[0x2D];
    char e2080602[0x29];
    char e2080802[0x30];
    char e1122625[0x2F];
    char e5090601[0x2F];
    char w200401[0x28];
    char e1122644[0x36];
    char e1122626[0x2E];
    char e6020801[0x1E];
    char e2010802[0x2E];
    char e1122621[0x30];
    char e1121601[0x1C];
    char e1122620[0x31];
    char e1122603[0x2A];
    char e200601[0x25];
    char e1122605[0x2C];
    char e1122606[0x2C];
    char e1122607[0x2C];
    char e1122608[0x2C];
    char e1122623[0x33];
    char e1122627[0x33];
    char e1122624[0x2D];
    char e202191[0x2B];
    char e1122643[0x2D];
    char e302251[0x32];
    char e302251_2[0x2A];
    char e211051[0x2F];
    char e5060801[0x34];
} MWSFSET_MES;

__attribute__((aligned(8))) const MWSFSET_MES lbl_eu_8051B7B0 = {
    "E1122617 mwPlySetAudioSw: handle is invalid.",
    "E6042001 mwPlySetVideoSw: handle is invalid.",
    "E1122640 mwPlyGetSfdHn: handle is invalid.",
    "E1122639 mwPlyGetAdxtHn: handle is invalid.",
    "E202232 mwPlyGetNumDropFrm: handle is invalid.",
    "E1122619 mwPlyGetNumSkipDec: handle is invalid.",
    "E1122628 mwPlySetBpicSkip mwPlySetPpicSkip: handle is invalid.",
    "E1122616 mwPlySetAudioCh: handle is invalid.",
    "E10911A mwPlySetAudioCh: Invalid ch no.",
    "E2080801 mwPlyGetNumAudioCh: handle is invalid.",
    "E2080601 mwPlySetVideoCh: handle is invalid.",
    "E2080602 mwPlySetVideoCh: Invalid ch no.",
    "E2080802 mwPlyGetNumVideoCh: handle is invalid.",
    "E1122625 mwPlySetLimitTime: handle is invalid.",
    "E5090601 mwPlyGetLimitTime: handle is invalid.",
    "W200401 mwPlyGetStat: handle is invalid",
    "E1122644 mwPlySetFrameOutputCycle: handle is invalid.",
    "E1122626 mwPlySetSyncMode: handle is invalid.",
    "E6020801 syncmode is invalid.",
    "E2010802 mwPlyGetSyncMode: handle is invalid.",
    "E1122621 mwPlyGetNumDecPool: handle is invalid.",
    "E1121601 mwPlyGetNumDecPool",
    "E1122620 mwPlyGetNumTotalDec: handle is invalid.",
    "E1122603 mwPlyGetTime; handle is invalid.",
    "E200601 mwPlyGetTime; can't get time",
    "E1122605 mwPlySetOutVol: handle is invalid.",
    "E1122606 mwPlyGetOutVol: handle is invalid.",
    "E1122607 mwPlySetOutPan: handle is invalid.",
    "E1122608 mwPlyGetOutPan: handle is invalid.",
    "E1122623 mwPlyGetNumSkipEmptyB: handle is invalid.",
    "E1122627 mwPlySetEmptyBpicSkip: handle is invalid.",
    "E1122624 mwPlyGetInputSj: handle is invalid.",
    "E202191 mwPlyGetPlyInf: handle is invalid.",
    "E1122643 mwPlyGetFlowInf: handle is invalid.",
    "E302251 mwPlySetSpeedRational: handle is invalid.",
    "E302251 mwPlySetSpeed: handle is invalid.",
    "E211051 mwPlySetFloatSpeed: handle is invalid.",
    "E5060801 mwPlySetUpdateTimeAuto: handle is invalid.",
};

static s32 mwsfset_IsEnable(MWSFDPLY* self) {
    if (self == NULL) return 0;
    return self->enable;
}

void MWSFD_SetAudioSw(MWSFDPLY* self, s32 sw) { SFD_SetCond(self->sfd, 6, sw); }

void MWSFD_SetVideoSw(MWSFDPLY* self, s32 sw) { SFD_SetCond(self->sfd, 5, sw); }

SfdHandle* mwPlyGetSfdHn(MWSFDPLY* self) {
    if (mwsfset_IsEnable(self) != 1) {
        MWSFSVM_Error(lbl_eu_8051B7B0.e1122640);
        return NULL;
    }
    return self->sfd;
}

s32 MWSFD_SetCond(MWSFDPLY* self, s32 id, s32 val) {
    return SFD_SetCond((self != NULL) ? self->sfd : NULL, id, val);
}

s32 MWSFD_GetCond(MWSFDPLY* self, s32 id, s32* val) {
    return SFD_GetCond((self != NULL) ? self->sfd : NULL, id, val);
}

ADXSTM* MWSFD_GetStmHn(MWSFDPLY* self) { return self->stm; }

void MWSFD_SetFlowLimit(MWSFDPLY* self, s32 min, s32 max) {
    MWSTM_SetFlowLimit(self->stm, min, max);
    MWSFLSC_SetFlowLimit(self, min);
}

s32 MWSFD_IsEnableHndl(MWSFDPLY* self) {
    if (self == NULL) return 0;
    return self->enable;
}

s32 mwPlyGetStat(MWSFDPLY* self) {
    s32 stat = mwPlyGetRareStat(self);

    if (self->lpSw == 1 && self->lpStart == 1 && (self->lpStat == 2 || self->lpStat == 3)) {
        if (stat == MWSFD_STAT_PREP || stat == MWSFD_STAT_PLAYEND) return MWSFD_STAT_PLAYING;
    }
    return stat;
}

/* State without hiding the restarts of an endless playback */
s32 mwPlyGetRareStat(MWSFDPLY* self) {
    s32 stat;

    if (mwsfset_IsEnable(self) != 1) {
        MWSFLIB_SetErrCode(-12);
        MWSFSVM_Error(lbl_eu_8051B7B0.w200401);
        return MWSFD_STAT_STOP;
    }
    stat = SFD_GetHnStat(self->sfd);
    if (stat < 0) return MWSFD_STAT_ERROR;
    if (criware_803A2258(self) != 0) return MWSFD_STAT_ERROR;
    if (self->stat == MWSFD_STAT_PLAYING) {
        if (stat == 4 || stat == 6) return MWSFD_STAT_PLAYING;
        return MWSFD_STAT_PREP;
    }
    return self->stat;
}

void MWSFSET_ExecSetCyclicFrameOutput(MWSFDPLY* self) {
    SfdHandle* sfd = self->sfd;

    if (self->cycleFrmOut == 1) {
        s32 fps;

        SFD_GetFps(sfd, &fps);
        if (fps != -1) {
            s32 num;
            s32 den;

            SFD_CalcCycleFromFps(fps, &num, &den);
            SFD_SetCyclicFrameOutput(sfd, num, den);
            self->cycleFrmOut = 0;
        }
    }
}

/* Playback time, ncount / tscale seconds */
void mwPlyGetTime(MWSFDPLY* self, s32* ncount, s32* tscale) {
    *ncount = 0;
    *tscale = 1;
    if (mwsfset_IsEnable(self) != 1) {
        MWSFSVM_Error(lbl_eu_8051B7B0.e1122603);
        return;
    }
    if (self->sfd != NULL) {
        if (SFD_GetTime(self->sfd, ncount, tscale) != 0) {
            MWSFLIB_SetErrCode(-309);
            MWSFSVM_Error(lbl_eu_8051B7B0.e200601);
        }
        if (*ncount < 0) {
            *ncount = 0;
            *tscale = 1;
        }
    }
}

void mwPlySetOutVol(MWSFDPLY* self, s32 vol) {
    if (mwsfset_IsEnable(self) != 1) {
        MWSFSVM_Error(lbl_eu_8051B7B0.e1122605);
        return;
    }
    MWSFRNA_SetOutVol(self, vol);
    MWSST_SetOutVol(&self->sst[0], vol);
    MWSST_SetOutVol(&self->sst[1], vol);
}

/* The volume two of the three sound outputs agree on, or the first that is
 * not zero */
s32 mwPlyGetOutVol(MWSFDPLY* self) {
    s32 vol;
    s32 rnaVol;
    s32 vol0;
    s32 vol1;

    if (mwsfset_IsEnable(self) != 1) {
        MWSFSVM_Error(lbl_eu_8051B7B0.e1122606);
        return 0;
    }
    if (self->sfd == NULL) return 0;
    rnaVol = MWSFRNA_GetOutVol(self);
    vol0 = MWSST_GetOutVol(&self->sst[0]);
    vol1 = MWSST_GetOutVol(&self->sst[1]);
    if (rnaVol == vol0 || rnaVol == vol1) {
        vol = rnaVol;
    } else if (rnaVol != 0) {
        vol = rnaVol;
    } else {
        if (vol0 != 0) vol1 = vol0;
        vol = vol1;
    }
    return vol;
}

/* Whether one of the sub streams has failed */
s32 criware_803A2258(MWSFDPLY* self) {
    MwsfSstHn* sst;

    sst = &self->sst[0];
    if (sst->state == 1 && MWSST_GetStat(sst) == 4) return 1;
    sst = &self->sst[1];
    if (sst->state == 1 && MWSST_GetStat(sst) == 4) return 1;
    return 0;
}
