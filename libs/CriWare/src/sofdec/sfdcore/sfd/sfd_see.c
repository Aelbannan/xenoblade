// sfd_see.c - seek information

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"


void sfsee_UpdateEByteRate(SfdHandle* self);

void SFSEE_InitHn(SfdSee* see) {
    see->avplay = NULL;
    see->seek.field_0x00 = 0;
    see->seek.time = -3;
    see->seek.timeUnit = 1;
}

s32 SFD_EntrySeek(SfdHandle* self, SfdAvp* avplay) {
    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF000151);
    }
    self->see.avplay = avplay;
    return 0;
}

void SFSEE_FixAvPlay(SfdHandle* self, s32 arg2, s32 arg3) {
    SfdAvp* avplay = self->see.avplay;

    if (avplay == NULL) return;
    if (avplay->fixTime < 0) {
        avplay->fixTime = arg2;
    }
    if (avplay->fixSize < 0) {
        avplay->fixSize = arg3;
    }
}

void sfsee_ExecHeadAnaly(SfdHandle* self);
void sfsee_ExecFinAnaly(SfdHandle* self);

void SFSEE_ExecServer(SfdHandle* self) {
    if (self->see.avplay != NULL) {
        sfsee_ExecHeadAnaly(self);
        sfsee_ExecFinAnaly(self);
    }
}

void sfsee_ExecHeadAnaly(SfdHandle* self) {
    s32 setup3_flag;
    s32 setup2_flag;
    s32 setup1_flag;
    s32 ok1;
    s32 ok2;
    SfdAvp* avplay = self->see.avplay;
    s32 r3, r4;

    if (avplay->state != 0) return;

    if (SFTRN_IsSetup(self, 3) != 0 && SFSET_GetCond(self, 6) == 1) {
        setup3_flag = 1;
        if (avplay->adxtSync.seek == 0)
            ok1 = 1;
        else
            ok1 = 0;
    } else {
        setup3_flag = 0;
        ok1 = 0;
    }
    if (ok1 != 0) return;

    if (SFTRN_IsSetup(self, 2) != 0 && SFSET_GetCond(self, 5) == 1) {
        setup2_flag = 1;
        if (avplay->audHd.state == 0)
            ok2 = 1;
        else
            ok2 = 0;
    } else {
        setup2_flag = 0;
        ok2 = 0;
    }
    if (ok2 != 0) return;

    setup1_flag = SFTRN_IsSetup(self, 1) != 0;
    if (setup1_flag) {
        avplay->mpsHd.state = 1;
        {
            if (avplay->fhd.info.active != 0 && avplay->fhd.info.byteRate > 0) {
                s32 fileSize = avplay->fileSize;
                s32 totalSize = avplay->fhd.info.maxPlyLenVid;
                if (fileSize > 0 && totalSize > 0) {
                    r3 = UTY_MulDiv(fileSize, 1000, totalSize);
                } else {
                    r3 = avplay->fhd.info.byteRate;
                }
            } else if (avplay->fhd.info.active != 0 && SFHDS_GetMuxVerNum(self) < 0x6C) {
                r3 = (avplay->mpsHd.picRate * 2048) / 2018;
            } else {
                r3 = avplay->mpsHd.picRate;
            }
        }
        r4 = avplay->mpsHd.timeUnit;
    } else if (setup2_flag) {
        r3 = avplay->audHd.byteRate;
        r4 = avplay->audHd.timeUnit;
    } else if (setup3_flag) {
        r3 = avplay->adxtSync.byteRate;
        r4 = avplay->adxtSync.timeUnit;
    } else {
        return;
    }

    avplay->byteRate = r3;
    avplay->timeUnit = r4;
    avplay->state = 1;
    sfsee_UpdateEByteRate(self);
}

s32 SFD_SetFileSize(SfdHandle* self, s32 fileSize) {
    SfdAvp* avplay;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF000159);
    }
    avplay = self->see.avplay;
    if (avplay == NULL) {
        return 0;
    }
    avplay->fileSize = fileSize;
    sfsee_UpdateEByteRate(self);
    return 0;
}

s32 SFD_SetTotTime(SfdHandle* self, s32 timeHi, s32 timeLo) {
    SfdAvp* avplay;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF00015A);
    }
    avplay = self->see.avplay;
    if (avplay == NULL) {
        return 0;
    }
    avplay->totalSize = timeHi;
    avplay->totalTime = timeLo;
    sfsee_UpdateEByteRate(self);
    return 0;
}

s32 SFD_SetByteRate(SfdHandle* self, s32 byteRate) {
    SfdAvp* avplay;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF00015B);
    }
    avplay = self->see.avplay;
    if (avplay == NULL) {
        return 0;
    }
    avplay->setByteRate = byteRate;
    sfsee_UpdateEByteRate(self);
    return 0;
}

s32 SFD_SetSeekPos(SfdHandle* self, s32 seekPos) {
    SfdAvp* avplay;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF00015C);
    }
    avplay = self->see.avplay;
    if (avplay == NULL) {
        return 0;
    }
    avplay->seekPos = seekPos;
    return 0;
}

// Fin analysis: once decoding is finishing up, accumulate the final playback
// position/time into the avplay handle from the seek target or stream header.
void sfsee_ExecFinAnaly(SfdHandle* self) {
    SfdSee* see = &self->see;
    SfdAvp* avplay = see->avplay;
    SfdSeekPos* seek = &see->seek;
    SfdTrn* trns;
    s32 updated;
    s32 startPos;
    s32 endPos;
    s32 streamEnd;

    if (SFCON_IsEndcodeSkip(self) != 0)
        return;

    updated = 0;

    if (avplay->finTime <= 0) {
        if (seek->time == -3)
            startPos = 0;
        else
            startPos = avplay->seekPos;
        if (startPos >= 0) {
            // Endcode position of the transport fed by transport 0's first
            // output slot; negative means it has not been seen yet.
            trns = self->trn;
            streamEnd = trns[self->buf[trns[0].termIdx].outTrn].field_0x20;
            endPos = (streamEnd < 0) ? -1 : streamEnd;
            if (endPos != -1) {
                avplay->finTime = startPos + endPos;
                updated = 1;
            }
        }
    }
    if (avplay->finSize <= 0 && self->tim.ttuB.time > 0) {
        avplay->finSize = self->tim.ttuB.time;
        updated = 1;
        avplay->finTimeUnit = self->tim.ttuB.unit;
    }

    if (updated)
        sfsee_UpdateEByteRate(self);
}

void sfsee_UpdateEByteRate(SfdHandle* self) {
    SfdAvp* avplay = self->see.avplay;
    s32 byteRate = avplay->setByteRate;

    if (byteRate > 0) {
        avplay->eByteRate = byteRate;
        return;
    }

    {
        s32 fileSize = avplay->fileSize;
        s32 totalSize = avplay->totalSize;
        s32 totalTime = avplay->totalTime;

        if (fileSize > 0 && totalSize > 0) {
            avplay->eByteRate = UTY_MulDiv(fileSize, totalTime, totalSize);
            return;
        }

        {
            s32 headerRate = avplay->byteRate;
            if (headerRate > 0) {
                avplay->eByteRate = headerRate;
                return;
            }

            if (fileSize <= 0) {
                fileSize = avplay->finTime;
            }
            if (totalSize <= 0) {
                totalSize = avplay->finSize;
                totalTime = avplay->finTimeUnit;
            }

            if (fileSize > 0 && totalSize > 0) {
                avplay->eByteRate = UTY_MulDiv(fileSize, totalTime, totalSize);
            } else {
                avplay->eByteRate = headerRate;
            }
        }
    }
}
