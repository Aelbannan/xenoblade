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

void SFSEE_FixAvPlay(SfdHandle* self, s32 video, s32 audio) {
    SfdAvp* avplay = self->see.avplay;

    if (avplay == NULL) return;
    if (avplay->fixVideo < 0) {
        avplay->fixVideo = video;
    }
    if (avplay->fixAudio < 0) {
        avplay->fixAudio = audio;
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
    s32 adxt;
    s32 mpv;
    s32 mps;
    s32 waitAdxt;
    s32 waitMpv;
    SfdAvp* avplay = self->see.avplay;
    s32 byteRate, fixedRate;

    if (avplay->state != 0) return;

    if (SFTRN_IsSetup(self, 3) != 0 && SFSET_GetCond(self, 6) == 1) {
        adxt = 1;
        if (avplay->adxtSync.seek == 0)
            waitAdxt = 1;
        else
            waitAdxt = 0;
    } else {
        adxt = 0;
        waitAdxt = 0;
    }
    if (waitAdxt != 0) return;

    if (SFTRN_IsSetup(self, 2) != 0 && SFSET_GetCond(self, 5) == 1) {
        mpv = 1;
        if (avplay->mpvHd.state == 0)
            waitMpv = 1;
        else
            waitMpv = 0;
    } else {
        mpv = 0;
        waitMpv = 0;
    }
    if (waitMpv != 0) return;

    mps = SFTRN_IsSetup(self, 1) != 0;
    if (mps) {
        avplay->mpsHd.state = 1;
        {
            if (avplay->fhd.info.active != 0 && avplay->fhd.info.byteRate > 0) {
                s32 fileSize = avplay->fileSize;
                s32 playTime = avplay->fhd.info.maxPlyLenVid;
                if (fileSize > 0 && playTime > 0) {
                    byteRate = UTY_MulDiv(fileSize, 1000, playTime);
                } else {
                    byteRate = avplay->fhd.info.byteRate;
                }
            } else if (avplay->fhd.info.active != 0 && SFHDS_GetMuxVerNum(self) < 0x6C) {
                byteRate = (avplay->mpsHd.byteRate * 2048) / 2018;
            } else {
                byteRate = avplay->mpsHd.byteRate;
            }
        }
        fixedRate = avplay->mpsHd.fixedRate;
    } else if (mpv) {
        byteRate = avplay->mpvHd.byteRate;
        fixedRate = avplay->mpvHd.fixedRate;
    } else if (adxt) {
        byteRate = avplay->adxtSync.byteRate;
        fixedRate = avplay->adxtSync.fixedRate;
    } else {
        return;
    }

    avplay->byteRate = byteRate;
    avplay->fixedRate = fixedRate;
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

s32 SFD_SetTotTime(SfdHandle* self, s32 time, s32 unit) {
    SfdAvp* avplay;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xFF00015A);
    }
    avplay = self->see.avplay;
    if (avplay == NULL) {
        return 0;
    }
    avplay->totTime = time;
    avplay->totTimeUnit = unit;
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

    if (avplay->finSize <= 0) {
        if (seek->time == -3)
            startPos = 0;
        else
            startPos = avplay->seekPos;
        if (startPos >= 0) {
            // Endcode position of the transport fed by transport 0's first
            // output slot; negative means it has not been seen yet.
            trns = self->trn;
            streamEnd = trns[self->buf[trns[0].outIdx].outTrn].endPos;
            endPos = (streamEnd < 0) ? -1 : streamEnd;
            if (endPos != -1) {
                avplay->finSize = startPos + endPos;
                updated = 1;
            }
        }
    }
    if (avplay->finTime <= 0 && self->tim.ttuB.time > 0) {
        avplay->finTime = self->tim.ttuB.time;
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
        s32 totTime = avplay->totTime;
        s32 totUnit = avplay->totTimeUnit;

        if (fileSize > 0 && totTime > 0) {
            avplay->eByteRate = UTY_MulDiv(fileSize, totUnit, totTime);
            return;
        }

        {
            s32 headerRate = avplay->byteRate;
            if (headerRate > 0) {
                avplay->eByteRate = headerRate;
                return;
            }

            if (fileSize <= 0) {
                fileSize = avplay->finSize;
            }
            if (totTime <= 0) {
                totTime = avplay->finTime;
                totUnit = avplay->finTimeUnit;
            }

            if (fileSize > 0 && totTime > 0) {
                avplay->eByteRate = UTY_MulDiv(fileSize, totUnit, totTime);
            } else {
                avplay->eByteRate = headerRate;
            }
        }
    }
}
