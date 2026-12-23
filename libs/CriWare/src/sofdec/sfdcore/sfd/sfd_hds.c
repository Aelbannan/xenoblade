// Analysis of the Sofdec header of a player.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_hds.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfh/sfh_types.h"

extern s32 SFMPS_GetConcatCnt(SfdHandle* self);

void sfhds_DoProcessHdr(SFHContext* hdr, SfdHdrInfo* out);
void sfhds_AnlyVideo(SFHContext* self, u32 a, s32* out);

void SFHDS_Init(void) { SFH_Init(); }


void SFHDS_InitFhd(SfdFhd* fhd) {
    fhd->info.active = 0;
    fhd->info.toolVerMajor = 0;
    fhd->info.toolVerMinor = 0;
    fhd->info.byteRate = 0;
    fhd->hdrSize = 0;
}

void SFHDS_FinishFhd(SfdFhd* fhd) {
    fhd->info.active = 0;
    fhd->info.byteRate = 0;
    fhd->hdrSize = 0;
}

/* Read a big-endian 32-bit word from an unaligned byte stream. */
static inline s32 sfhds_ReadBe32(const u8* p) {
    s32 val;

    val = *p++;
    val <<= 8;
    val |= *p++;
    val <<= 8;
    val |= *p++;
    val <<= 8;
    val |= *p;
    return val;
}

/* Install a new header image. Scans back from buf for the 0x1BF sync
 * marker (at buf-6 or buf-8), validates it via a throwaway SFHContext,
 * notifies the registered callback, copies up to 0x800 bytes into the
 * in-object header buffer and runs the analyzer over it. */
s32 SFHDS_SetHdr(SfdHandle* self, s32 type, u8* buf, s32 size, s32* outFlag) {
    SFHContext probeCtx;
    SFHContext ctx;
    SFHContext* sfh;
    SfdFhd* fhd;
    s32 copySize;
    s32 hdrSize;
    u8* start;
    s32 valid;
    s32 flag;

    *outFlag = 0;
    if (type != 2)
        return 0;

    start = buf - 6;
    hdrSize = size + 6;
    if (sfhds_ReadBe32(start) != 0x1BF) {
        /* retry two bytes further back */
        start -= 2;
        hdrSize += 2;
        if (sfhds_ReadBe32(start) != 0x1BF)
            return 0;
    }

    sfh = SFH_Create(start - 0xC, hdrSize + 0xC, &probeCtx);
    {
        s32 isHdr;
        if (sfh == NULL) {
            isHdr = 0;
        } else {
            if (SFH_IsSfdHeader(sfh, &valid) == 0)
                valid = 0;
            SFH_Destroy(sfh);
            isHdr = valid;
        }
        if (isHdr == 0)
            return 0;
    }

    {
        SfdHeaderFn fn = self->hdrCb;
        void* arg = self->hdrCbArg;
        if (fn != NULL)
            fn(arg, start - 0xC, hdrSize + 0xC);
    }

    if (self->fhd.info.active != 0) {
        flag = 0;
    } else {
        copySize = 0x800;
        if (hdrSize + 0xC < 0x800)
            copySize = hdrSize + 0xC;
        MEM_Copy(self->fhd.hdrBuf, start - 0xC, copySize);
        self->fhd.hdrSize = copySize;

        sfh = SFH_Create(self->fhd.hdrBuf, self->fhd.hdrSize, &ctx);
        if (sfh == NULL) {
            SFLIB_SetErr(NULL, 0xFF000232);
        } else {
            sfhds_DoProcessHdr(sfh, &self->fhd.info);
            SFH_Destroy(sfh);
        }

        self->picInf.numElemAud = self->fhd.info.numElemAud;
        self->picInf.numElemVid = self->fhd.info.numElemVid;
        self->picInf.numElemPrv = self->fhd.info.numElemPrv;

        if (self->see.avplay == NULL) {
            fhd = NULL;
        } else if (SFMPS_GetConcatCnt(self) > 0) {
            fhd = NULL;
        } else {
            fhd = (SfdFhd*)&self->see.avplay->hdrImage;
        }
        if (fhd != NULL) {
            *fhd = self->fhd;
        }

        flag = 1;
    }

    *outFlag = flag;
    return 1;
}

/* Re-parse the concatenated-file header: copy 0x898 bytes of header image
 * from concatHdr+0xC into the in-object work area, then run the analyzer. */
void SFHDS_ReprocessHdr(SfdHandle* self) {
    SFHContext ctx;
    SFHContext* sfh;
    SfdFhd* fhd;

    if (self->see.avplay == NULL) {
        fhd = NULL;
    } else if (SFMPS_GetConcatCnt(self) > 0) {
        fhd = NULL;
    } else {
        fhd = (SfdFhd*)&self->see.avplay->hdrImage;
    }

    if (fhd != NULL) {
        self->fhd = *fhd;
        sfh = SFH_Create(self->fhd.hdrBuf, self->fhd.hdrSize, &ctx);
        if (sfh == NULL) {
            SFLIB_SetErr(NULL, 0xFF000232);
        } else {
            sfhds_DoProcessHdr(sfh, &self->fhd.info);
            SFH_Destroy(sfh);
        }

        self->picInf.numElemAud = self->fhd.info.numElemAud;
        self->picInf.numElemVid = self->fhd.info.numElemVid;
        self->picInf.numElemPrv = self->fhd.info.numElemPrv;
    }
}

static inline s32 sfhds_FindStmId(SFHContext* hdr, s32 start, s32 end, s32* exist) {
    s32 i;
    for (i = start; i <= end; i++) {
        if (SFH_IsExistStmId(hdr, i, exist) != 0 && *exist != 0)
            return i;
    }
    return 0;
}

/* Run the full header analysis over an SFHContext, filling out. */
void sfhds_DoProcessHdr(SFHContext* hdr, SfdHdrInfo* out) {
    s32 valid;
    s32 byteRate;
    s32 toolMaj;
    s32 toolMin;
    s32 packSiz, pketSizLen, packType, hdrSize;
    s32 maxFrmNum, maxPlyLenVid, maxPlyLenAud, numElemPrv, numElemVid, numElemAud, numElemTot;
    s32 existBD;
    s32 existBF;
    s32 existAud;
    s32 existVid;
    s32 elemSmpHz, elemChNum, elemLayer, elemCodecAud;
    s32 ver;
    s32 v;
    s32 id;

    if (SFH_IsSfdHeader(hdr, &valid) == 0)
        valid = 0;
    if (valid == 0)
        return;

    if (SFH_AnlyHdrToolVer(hdr, &toolMaj, &toolMin) == 0) {
        toolMaj = 0;
        toolMin = 0;
    }
    {
        s32 maj = toolMaj;
        out->toolVerMajor = maj;
        {
            s32 min = toolMin;
            out->toolVerMinor = min;
            ver = min + maj * 100;
        }
    }

    if (SFH_AnlyByteRate(hdr, &byteRate) == 0)
        byteRate = 0;
    /* old tool versions stored the byte rate negated */
    if (ver < 0x6E)
        byteRate = -byteRate;
    out->byteRate = byteRate;

    if (SFH_AnlyHdrSiz(hdr, &hdrSize) == 0)
        v = -1;
    else
        v = hdrSize;
    out->hdrSize = v;

    if (SFH_AnlyPackType(hdr, &packType) == 0)
        v = -1;
    else
        v = packType;
    out->packType = v;

    if (SFH_AnlyPketSizLen(hdr, &pketSizLen) == 0)
        v = -1;
    else
        v = pketSizLen;
    out->pketSizLen = v;
    if (v == -1)
        out->pketSizLen = 2;

    if (SFH_AnlyPackSiz(hdr, &packSiz) == 0)
        v = -1;
    else
        v = packSiz;
    out->packSiz = v;

    if (SFH_AnlyNumElemTot(hdr, &numElemTot) == 0)
        v = -1;
    else
        v = numElemTot;
    out->numElemTot = v;

    if (SFH_AnlyNumElemAud(hdr, &numElemAud) == 0)
        v = -1;
    else
        v = numElemAud;
    out->numElemAud = v;

    if (SFH_AnlyNumElemVid(hdr, &numElemVid) == 0)
        v = -1;
    else
        v = numElemVid;
    out->numElemVid = v;

    if (SFH_AnlyNumElemPrv(hdr, &numElemPrv) == 0)
        v = -1;
    else
        v = numElemPrv;
    out->numElemPrv = v;

    if (SFH_AnlyMaxPlyLenAud(hdr, &maxPlyLenAud) == 0)
        v = -1;
    else
        v = maxPlyLenAud;
    out->maxPlyLenAud = v;

    if (SFH_AnlyMaxPlyLenVid(hdr, &maxPlyLenVid) == 0)
        v = -1;
    else
        v = maxPlyLenVid;
    out->maxPlyLenVid = v;

    if (SFH_AnlyMaxFrmNum(hdr, &maxFrmNum) == 0)
        v = -1;
    else
        v = maxFrmNum;
    out->maxFrmNum = v;

    if (SFH_IsExistStmId(hdr, 0xBD, &existBD) != 0 && existBD != 0)
        v = 0xBD;
    else
        v = 0;
    out->audStmId = v;

    if (SFH_IsExistStmId(hdr, 0xBF, &existBF) != 0 && existBF != 0)
        v = 0xBF;
    else
        v = 0;
    out->vidStmId = v;

    /* find the first private-stream audio element id in 0xC0..0xDF */
    out->audElemId = sfhds_FindStmId(hdr, 0xC0, 0xDF, &existAud);

    /* find the first private-stream video element id in 0xE0..0xEF */
    out->vidElemId = sfhds_FindStmId(hdr, 0xE0, 0xEF, &existVid);

    if (out->audElemId != 0) {
        id = out->audElemId;
        if (SFH_AnlyElemCodecAud(hdr, id, &elemCodecAud) == 0)
            v = -1;
        else
            v = elemCodecAud;
        out->elemCodecAud = v;

        if (SFH_AnlyElemLayer(hdr, id, &elemLayer) == 0)
            v = -1;
        else
            v = elemLayer;
        out->elemLayer = v;

        if (SFH_AnlyElemChNum(hdr, id, &elemChNum) == 0)
            v = -1;
        else
            v = elemChNum;
        out->elemChNum = v;

        if (SFH_AnlyElemSmpHz(hdr, id, &elemSmpHz) == 0)
            v = -1;
        else
            v = elemSmpHz;
        out->elemSmpHz = v;
    }

    sfhds_AnlyVideo(hdr, out->vidElemId, out->video);
    out->active = 1;
}


void sfhds_AnlyVideo(SFHContext* self, u32 a, s32* out) {
    s32 tEff, tCodec, tBitRate, tPicRate, tColType, tPicType, tFixFlg, tShcFixFlg, tExpand, tGopN, tGopM;
    s32 v;

    if (SFH_AnlyElemCodecVid(self, a, &tCodec) == 0)
        v = -1;
    else
        v = tCodec;
    out[0] = v;

    if (SFH_AnlyElemBitRate(self, a, &tBitRate) == 0)
        v = -1;
    else
        v = tBitRate;
    out[1] = v;

    if (SFH_AnlyElemPicSz(self, a, &out[2], &out[3]) == 0) {
        out[2] = -1;
        out[3] = -1;
    }

    if (SFH_AnlyElemPicRate(self, a, &tPicRate) == 0)
        v = -1;
    else
        v = tPicRate;
    out[4] = v;

    if (SFH_IsEffFtrInf(self, a, &tEff) == 0)
        tEff = 0;
    out[5] = (tEff != 0);
    if (tEff == 0)
        return;

    if (SFH_AnlyFtrColType(self, a, &tColType) == 0)
        v = -1;
    else
        v = tColType;
    out[6] = v;

    if (SFH_AnlyFtrPicType(self, a, &tPicType) == 0)
        v = -1;
    else
        v = tPicType;
    out[7] = v;

    if (SFH_AnlyFtrFixFlg(self, a, &tFixFlg) == 0)
        v = -1;
    else
        v = tFixFlg;
    out[8] = v;

    if (SFH_AnlyFtrShcFixFlg(self, a, &tShcFixFlg) == 0)
        v = -1;
    else
        v = tShcFixFlg;
    out[9] = v;

    if (SFH_AnlyFtrExpand(self, a, &tExpand) == 0)
        v = -1;
    else
        v = tExpand;
    out[10] = v;

    if (SFH_AnlyFtrGopN(self, a, &tGopN) == 0)
        v = -1;
    else
        v = tGopN;
    out[11] = v;

    if (SFH_AnlyFtrGopM(self, a, &tGopM) == 0)
        v = -1;
    else
        v = tGopM;
    out[12] = v;
}

int SFHDS_GetMuxVerNum(SfdHandle* self) {
    if (self->fhd.info.active != 0) {
        return self->fhd.info.toolVerMajor * 100 + self->fhd.info.toolVerMinor;
    }
    return 0;
}

int SFHDS_GetColType(SfdHandle* self) {
    SfdHdrInfo* info = &self->fhd.info;
    s32* video = info->video;
    if (info->active == 0) return -1;
    if (video[5] != 0) return video[6];
    return -1;
}

const char* fn_803C3300(void) { return SFLIB_libwork.decErrMsg; }
