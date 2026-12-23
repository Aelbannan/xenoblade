// ADXF library: files and archives.
// libs/CriWare/src/adx/adxf/adx_fs.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxf/adxf.h"
#include "libs/CriWare/src/adx/adxf/adxf_mes.h"
#include "libs/CriWare/src/adx/adxf/adx_fcch.h"
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"

char* CRICRW_Strncpy(char* dst, s32 size, const char* src, s32 len);

__attribute__((aligned(8))) const ADXF_MES adxf_mes = {
    "E9040801:partition ID is range outside.(adxf_ChkPrmPt)",
    "E9040802:'ptinfo' is NULL.(adxf_ChkPrmPt)",
    "E20040917 : It is impossible to load AFS files in parallel.",
    "E2005121504 : NULL pointer is passed.",
    "E1110701:'tmpbuf' is null.(load partition)",
    "E1110702:'tbsize' <= 0.(load partition)",
    "E0042401:multi-load partition.(load partition)",
    "E9040804:can't open file.(load partition)",
    "E9040832:'adxf' is NULL.(adxf_GetStat)",
    "E0041303:illigal parameter 'ptid'.(adxf_GetPtStat)",
    "E0120401:'buf' isn't 32byte alignment.(adxf_ReadNw)",
    "AFS",
    "E0040701:Unacceptable format(not AFS).(adxf_GetPtStat)",
    "E0040702:Unacceptable number of file.(adxf_GetPtStat)",
    "E2122501:AFS file has 128MB or more of inside file.(adxf_GetPtStat)",
    "E04041201:not enough ADXF handle (adxf_CreateAdxFs)",
    "E02111001:can't create stm handle (adxf_CreateAdxFs)",
    "E9081901:illigal parameter fname=null.(adxf_SetFileInfoEx)",
    "E9040828:'adxf' is NULL.(adxf_GetFsizeSct)",
    "E2005121501 : NULL pointer is passed.",
    "E2005121502 : NULL pointer is passed.",
    "E2005121503 : NULL pointer is passed.",
    "E9040811:'adxf' is NULL.(adxf_ReadSj32)",
    "E9040812:'nsct'is negative.(adxf_ReadSj32)",
    "E9040813:'sj'is NULL.(adxf_ReadSj32)",
    "E9040816:'adxf' is NULL.(adxf_ReadNw32)",
    "E9040817:'nsct' is negative.(adxf_ReadNw32)",
    "E2006080701:Buffer size must be less than 2GB.",
    "E9040818:'buf' is NULL.(adxf_ReadNw32)",
    "E9040821:'sj' must be NULL.(adxf_ReadNw32)",
    "E9040822:'adxf' is NULL.(adxf_Stop)",
    "E9040823:'adxf->stm' is NULL.(adxf_Stop)",
    "E2092301:'adxf' is NULL.(adxf_StopNw)",
    "E2092302:'adxf->stm' is NULL.(adxf_StopNw)",
    "E9040825:'adxf' is NULL.(adxf_Seek)",
    "E9040826:'type' is illigal.(adxf_Seek)",
    "E9040827:'adxf' is NULL.(ADXF_Tell)",
    "E2005101910:'adxf' is NULL.(adxf_GetFsizeByte)",
    "E2005101911:'adxf' is NULL.(adxf_GetFsizeByte64)",
    "E9040830:'adxf' is NULL.(adxf_GetNumReqSct)",
    "E9040831:'adxf' is NULL.(adxf_GetNumReadSct)",
    "E9040828:Partition ID is out of range.",
    "E2008110501:Loading of partition is not completed.",
    "E9040828:File ID is out of range.",
    "E0041201:state is reading(ADXF_SetReqRdSct)",
    "E2005072901: NULL pointer is passed.",
};


/* .bss of this unit, defined at the end of the file */
extern u8* adxf_ldpt_buf;          /* where the header of the archive is read to ... */
extern s32 adxf_ldpt_rdsct;         /* ... and its size */
extern u8 adxf_ldpt_work[0x2080];

s32 adxf_LoadPtBothNw(s32 ptid, s32 srcPtid, s32 srcFlid, const char* fname, void* dir, s32 ofst, s32 nsct,
                      ADXF_PTINFO* ptinfo, u8* tmpbuf, s32 tbsize, s32 type);
s32 adxf_GetPtStat(s32 ptid);
ADXF* adxf_CreateAdxFs(void);
s32 adxf_ReadNw32(ADXF* adxf, s32 nsct, void* buf);
s32 adxf_Stop(ADXF* adxf);
void adxf_ExecOne(ADXF* adxf);
s32 adxf_Seek(ADXF* adxf, s32 pos, s32 type);
s32 adxf_GetFnameRangeEx(s32 ptid, s32 flid, char* fname, void** dir, s32* ofst, s32* nsct, s32* size);

static inline void adxf_PutLog(u8 cmd, u8 end, const void* obj, s32 prm1, s32 prm2) {
    ADXF_LOG* log = &adxf_cmd_hstry[adxf_hstry_no % ADXF_MAX_LOG];

    if (end == 0) adxf_cmd_ncall[cmd]++;
    log->cmd = cmd;
    log->end = end;
    log->cnt = adxf_cmd_ncall[cmd];
    log->obj = obj;
    log->prm1 = prm1;
    log->prm2 = prm2;
    adxf_hstry_no = adxf_hstry_no % ADXF_MAX_LOG + 1;
}

static s32 adxf_IsOpened(ADXF* adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e2005121504);
        return 0;
    }
    return ADXSTM_IsOpened(adxf->stm);
}

static s32 adxf_GetStat(ADXF* adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040832);
        return -3;
    }
    return adxf->stat;
}

/* Runs the file server until the file has been opened or the request dropped */
static void adxf_WaitOpen(ADXF* adxf) {
    while (1) {
        if (adxf_IsOpened(adxf) == 1) break;
        if (ADXSTM_IsOpenReq(adxf->stm) == 0) break;
        ADXT_ExecFsSvr();
    }
}

static inline void adxf_Close(ADXF* adxf) {
    ADXSTM* stm;

    adxf_PutLog(ADXF_CMD_CLOSE, 0, adxf, -1, -1);
    if (adxf != NULL) {
        adxf_WaitOpen(adxf);
        if (adxf->stat == ADXF_STAT_READING) adxf_Stop(adxf);
        if (adxf->stm != NULL) {
            adxf->used = 0;
            stm = adxf->stm;
            adxf->stm = NULL;
            ADXSTM_ReleaseFile(stm);
            ADXSTM_Destroy(stm);
        }
        memset(adxf, 0, sizeof(ADXF));
        adxf_PutLog(ADXF_CMD_CLOSE, 1, adxf, -1, -1);
    }
}

static s32 adxf_ReadNw(ADXF* adxf, s32 nsct, void* buf) {
    if ((u32)buf & 0x1F) {
        ADXERR_CallErrFunc1_(adxf_mes.e0120401);
        return -3;
    }
    return adxf_ReadNw32(adxf, nsct, buf);
}

/* Ends the loading of an archive */
static inline void adxf_ClosePt(void) {
    adxf_Close(adxf_ldptnw_hn);
    adxf_ldptnw_hn = NULL;
    adxf_flno = 0;
    adxf_ldpt_rdsct = 0;
}

s32 ADXF_LoadPartitionNw(s32 ptid, const char* fname, void* dir, ADXF_PTINFO* ptinfo) {
    u8* tmpbuf;
    s32 ret;

    ADXCRS_Enter();
    tmpbuf = (u8*)(((u32)adxf_ldpt_work + 0x1F) & ~0x1F);
    ret = adxf_LoadPtBothNw(ptid, 0, 0, fname, dir, 0, ADXF_NSCT_ALL, ptinfo, tmpbuf, ADXF_SCT_SIZE, 0);
    ADXCRS_Leave();
    return ret;
}

/* Begins to load an archive: the file `fname`, or file `srcFlid` of the archive `srcPtid` */
s32 adxf_LoadPtBothNw(s32 ptid, s32 srcPtid, s32 srcFlid, const char* fname, void* dir, s32 ofst, s32 nsct,
                      ADXF_PTINFO* ptinfo, u8* tmpbuf, s32 tbsize, s32 type) {
    ADXF* adxf;
    s32 ret;
    s32 ptOfst, ptNsct, ptSize;
    s32 srcOfst, srcNsct, srcSize;
    void* srcDir;

    if (adxf_ldptnw_last_stat == ADXF_STAT_READING) {
        ADXERR_CallErrFunc1_(adxf_mes.e20040917);
        return -1;
    }

    if (adxf_ldptnw_hn != NULL) {
        adxf_Close(adxf_ldptnw_hn);
        adxf_ldptnw_hn = NULL;
    }

    adxf_ldptnw_ptid = -1;
    adxf_ldptnw_last_stat = ADXF_STAT_STOP;

    if (tmpbuf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e1110701);
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return -3;
    }
    if (tbsize <= 0) {
        ADXERR_CallErrFunc1_(adxf_mes.e1110702);
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return -3;
    }

    if ((u32)ptid > ADXF_MAX_PT - 1) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040801);
        ret = -3;
    } else if (ptinfo == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040802);
        ret = -3;
    } else {
        ret = 0;
    }
    if (ret < 0) {
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return ret;
    }

    if (adxf_ldptnw_ptid >= 0) {
        ADXERR_CallErrFunc1_(adxf_mes.e0042401);
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return -1;
    }

    adxf_ldptnw_last_stat = ADXF_STAT_READING;
    adxf_ldptnw_ptid = ptid;
    adxf_flno = 0;
    memset(ptinfo, 0, 0x11C);
    adxf_ptinfo[ptid] = ptinfo;
    ptinfo->field_0x00 = 0;

    if (fname == NULL) {
        adxf_PutLog(ADXF_CMD_OPENAFS, 0, (void*)srcPtid, srcFlid, -1);
        adxf = adxf_CreateAdxFs();
        if (adxf != NULL) {
            if (adxf_GetFnameRangeEx(srcPtid, srcFlid, NULL, &srcDir, &srcOfst, &srcNsct, &srcSize) >= 0) {
                ADXF_PTINFO* src;

                adxf->ofst = srcOfst;
                adxf->dir = srcDir;
                adxf->pos = 0;
                src = adxf_ptinfo[srcPtid];
                adxf->fnsct = srcNsct;
                ADXSTM_BindFileNw(adxf->stm, src->fname, adxf->dir, srcOfst, (s64)srcSize);
            }
        }
        adxf_PutLog(ADXF_CMD_OPENAFS, 1, (void*)srcPtid, srcFlid, -1);
        adxf_ldptnw_hn = adxf;
        if (adxf == NULL) {
            ADXERR_CallErrFunc1_(adxf_mes.e9040804);
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return -1;
        }
        ret = adxf_GetFnameRangeEx(srcPtid, srcFlid, ptinfo->fname, &dir, &ptOfst, &ptNsct, &ptSize);
        if (ret < 0) {
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return ret;
        }
        ptinfo->ofst = ptOfst;
    } else {
        void* fdir;

        CRICRW_Strncpy(ptinfo->fname, 0x100, fname, 0x100);
        fdir = dir;
        adxf_PutLog(ADXF_CMD_OPEN, 0, ptinfo->fname, (s32)fdir, -1);
        adxf = adxf_CreateAdxFs();
        if (adxf != NULL) {
            adxf->ofst = ofst;
            adxf->dir = fdir;
            adxf->pos = 0;
            adxf->fnsct = nsct;
            ADXSTM_BindFileNw(adxf->stm, ptinfo->fname, fdir, ofst, (s64)nsct << 11);
        }
        adxf_PutLog(ADXF_CMD_OPEN, 1, ptinfo->fname, (s32)fdir, -1);
        adxf_ldptnw_hn = adxf;
        if (adxf == NULL) {
            ADXERR_CallErrFunc1_(adxf_mes.e9040804);
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return -1;
        }
        ptinfo->ofst = ofst;
    }

    ptinfo->dir = dir;
    ptinfo->field_0x0e = 0;
    ptinfo->type = type;
    adxf_ldpt_buf = tmpbuf;
    adxf_ldpt_rdsct = tbsize / ADXF_SCT_SIZE;
    ptinfo->nfile = 0;
    return 0;
}

s32 ADXF_GetPtStat(s32 ptid) {
    s32 stat;

    ADXCRS_Enter();
    stat = adxf_GetPtStat(ptid);
    ADXCRS_Leave();
    return stat;
}

/* AFS files are little endian */
#define ADXF_GET_LE32(p) ((u32)(p)[0] | ((u32)(p)[1] << 8) | ((u32)(p)[2] << 16) | ((u32)(p)[3] << 24))

/* Goes on with the loading of archive `ptid`: "AFS\0", the number of files, then the
 * offset and the size of every file */
s32 adxf_GetPtStat(s32 ptid) {
    ADXF_PTINFO* pt;
    u8* buf;
    s32 ofs;
    ADXF* cur;
    s32 nfiles;
    s32 opened;
    ADXF* adxf;
    s32 val;
    s32 sct;
    u16* sctTop;
    u8* p;
    u16* sctSize;
    s32* byteTop;
    s32 i;
    s32 cnt;
    s32* byteSize;
    s8 stat;

    sctSize = NULL;
    sctTop = NULL;
    byteSize = NULL;
    byteTop = NULL;

    if (ptid != adxf_ldptnw_ptid) {
        ADXERR_CallErrFunc1_(adxf_mes.e0041303);
        return -3;
    }
    cur = adxf_ldptnw_hn;
    if (cur == NULL && adxf_ldptnw_ptid != -1) return adxf_ldptnw_last_stat;

    stat = adxf_GetStat(adxf_ldptnw_hn);
    if (stat == ADXF_STAT_ERROR) {
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return ADXF_STAT_ERROR;
    }
    adxf = adxf_ldptnw_hn;
    ADXCRS_Enter();
    opened = adxf_IsOpened(adxf);
    ADXCRS_Leave();
    if (opened == 0) return adxf_ldptnw_last_stat;

    if (stat == ADXF_STAT_STOP) {
        if (adxf_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, adxf_ldpt_buf) < 0) {
            adxf_Close(adxf_ldptnw_hn);
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return ADXF_STAT_ERROR;
        }
        return adxf_ldptnw_last_stat;
    }

    adxf_ldptnw_last_stat = stat;
    if (stat != ADXF_STAT_READEND) return stat;

    pt = adxf_ptinfo[ptid];
    if (pt->type == 1) {
        byteTop = &pt->tbl.byte.top;
        byteSize = byteTop + 1;
    } else {
        sctTop = &pt->tbl.sct.top;
        sctSize = sctTop + 1;
    }
    if (pt->nfile == 0) {
        buf = adxf_ldpt_buf;
        if (memcmp(buf, adxf_mes.afs, 3) != 0) {
            ADXERR_CallErrFunc1_(adxf_mes.e0040701);
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_ClosePt();
            return adxf_ldptnw_last_stat;
        }
        nfiles = ADXF_GET_LE32(buf + 4);
        if (nfiles > 0x10000) {
            ADXERR_CallErrFunc1_(adxf_mes.e0040702);
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_ClosePt();
            return adxf_ldptnw_last_stat;
        }
        pt->nentry = nfiles;
        pt->nfile = pt->nentry;
        if (pt->type == 1) {
            pt->size = ((pt->nfile + 1) * 4 + 0x11C) & ~3;
        } else {
            pt->size = ((pt->nfile + 1) * 2 + 0x11A) & ~3;
        }
        if (pt->type == 1) {
            *byteTop = ADXF_GET_LE32(adxf_ldpt_buf + 8);
        } else {
            *sctTop = (s32)ADXF_GET_LE32(adxf_ldpt_buf + 8) / ADXF_SCT_SIZE;
        }
        i = 3;
    } else {
        i = 1;
    }

    cnt = adxf_ldpt_rdsct * ADXF_SCT_SIZE / 4;
    for (ofs = i * 4; i < cnt; ofs += 8, i += 2) {
        if (pt->type == 1) {
            byteSize[adxf_flno++] = ADXF_GET_LE32(adxf_ldpt_buf + ofs);
        } else {
            p = adxf_ldpt_buf + ofs;
            val = ADXF_GET_LE32(p);
            sct = val / ADXF_SCT_SIZE;
            if (val % ADXF_SCT_SIZE > 0) sct++;
            if ((sct & 0xFFFF0000) != 0) {
                ADXERR_CallErrFunc1_(adxf_mes.e2122501);
                adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
                adxf_ClosePt();
                return adxf_ldptnw_last_stat;
            }
            sctSize[adxf_flno++] = sct;
        }
        if (adxf_flno >= pt->nfile) {
            adxf_ldptnw_last_stat = ADXF_STAT_READEND;
            adxf_ClosePt();
            break;
        }
    }
    if (i >= cnt) {
        /* the header goes on */
        if (adxf_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, adxf_ldpt_buf) < 0) {
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_ClosePt();
        } else {
            adxf_ldptnw_last_stat = adxf_GetStat(adxf_ldptnw_hn);
        }
    }
    return adxf_ldptnw_last_stat;
}

ADXF* adxf_CreateAdxFs(void) {
    s32 i;
    ADXF* p;
    ADXF* adxf = NULL;

    for (p = adxf_obj, i = 0; i < ADXF_MAX_HN; p++, i++) {
        if (p->used == 0) {
            adxf = &adxf_obj[i];
            break;
        }
    }
    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e04041201);
        return NULL;
    }
    adxf->stm = ADXSTM_Create(NULL, 0x100);
    if (adxf->stm == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e02111001);
        return NULL;
    }
    adxf->stat = ADXF_STAT_STOP;
    adxf->rdPos = 0;
    adxf->reqSct = 0;
    adxf->rdSct = 0;
    adxf->reqRdSct = 0x200;
    adxf->sjFlg = 0;
    adxf->sj = NULL;
    adxf->stopReq = 0;
    adxf->used = 1;
    return adxf;
}

ADXF* ADXF_OpenNw(const char* fname, void* dir) {
    ADXF* adxf;

    ADXCRS_Enter();
    if (fname == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e2005121503);
        adxf = NULL;
    } else {
        adxf_PutLog(ADXF_CMD_OPEN, 0, fname, (s32)dir, -1);
        adxf = adxf_CreateAdxFs();
        if (adxf != NULL) {
            if (fname == NULL) {
                ADXERR_CallErrFunc1_(adxf_mes.e2005121501);
            } else {
                adxf->dir = dir;
                adxf->pos = 0;
                adxf->fnsct = ADXF_NSCT_ALL;
                ADXSTM_BindFileNw(adxf->stm, fname, dir, 0, (s64)ADXF_NSCT_ALL * ADXF_SCT_SIZE);
            }
        }
        adxf_PutLog(ADXF_CMD_OPEN, 1, fname, (s32)dir, -1);
    }
    ADXCRS_Leave();
    return adxf;
}

s32 ADXF_IsOpened(ADXF* adxf) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxf_IsOpened(adxf);
    ADXCRS_Leave();
    return ret;
}

void ADXF_Close(ADXF* adxf) {
    ADXCRS_Enter();
    adxf_Close(adxf);
    ADXCRS_Leave();
}

void ADXF_CloseAll(void) {
    s32 i;
    ADXF* adxf;

    ADXCRS_Enter();
    for (i = 0, adxf = adxf_obj; i < ADXF_MAX_HN; i++, adxf++) {
        if (adxf->used == 1) adxf_Close(adxf);
    }
    ADXCRS_Leave();
}

/* Begins to read `nsct` sectors into `sj`; returns how many there are */
s32 adxf_read_sj32(ADXF* adxf, s32 nsct, SJ sj) {
    s32 len;
    s32 ret;

    if (ADXSTM_GetStat(adxf->stm) != ADXSTM_STAT_STOP) ADXSTM_Stop(adxf->stm);

    ADXCRS_Lock();
    adxf->rdPos = adxf->ofst + adxf->pos;
    len = adxf->fnsct - adxf->pos;
    if (nsct < len) len = nsct;
    adxf->reqSct = len;
    adxf->rdSct = 0;

    if (len == 0) {
        adxf->stat = ADXF_STAT_READEND;
        ret = 0;
    } else {
        ADXSTM_SetEos(adxf->stm, -1);
        ADXSTM_SetSj(adxf->stm, sj);
        ADXSTM_SetReqRdSize(adxf->stm, adxf->reqRdSct);
        adxf->stat = ADXF_STAT_READING;
        adxf->stopReq = 0;
        ADXSTM_SetPause(adxf->stm, 0);
        ADXSTM_Seek(adxf->stm, adxf->pos);
        ADXSTM_Start2(adxf->stm, adxf->reqSct);
        ret = adxf->reqSct;
    }
    ADXCRS_Unlock();
    return ret;
}

s32 adxf_ReadNw32(ADXF* adxf, s32 nsct, void* buf) {
    s32 size;
    SJ sj;
    s32 ret;
    s32 openReq;
    s32 opened;

    adxf_PutLog(ADXF_CMD_READ, 0, adxf, nsct, (s32)buf);

    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040816);
        return -3;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040817);
        return -3;
    }
    if (nsct >= 0x100000) {
        ADXERR_CallErrFunc1_(adxf_mes.e2006080701);
        return -3;
    }
    if (buf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040818);
        return -3;
    }
    if (adxf->stat == ADXF_STAT_READING) return 0;

    ADXCRS_Lock();
    openReq = ADXSTM_IsOpenReq(adxf->stm);
    opened = adxf_IsOpened(adxf);
    ADXCRS_Unlock();
    if (openReq == 0 && opened == 0) {
        adxf->stat = ADXF_STAT_ERROR;
        return -1;
    }

    ADXCRS_Lock();
    if (adxf->sj != NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040821);
        ADXCRS_Unlock();
        return -1;
    }
    ADXCRS_Unlock();

    size = nsct * ADXF_SCT_SIZE;
    sj = SJRBF_Create(buf, size, 0);
    if (sj == NULL) return -2;

    ADXCRS_Lock();
    adxf->buf = buf;
    adxf->bufSize = size;
    adxf->sj = sj;
    if (adxf_ocbi_fg == 1) ADXF_Ocbi(buf, size);
    ret = adxf_read_sj32(adxf, nsct, adxf->sj);
    if (ret <= 0) {
        ADXCRS_Lock();
        if (adxf->sj != NULL) {
            adxf->sj->vtbl->Destroy(adxf->sj);
            adxf->sj = NULL;
        }
        ADXCRS_Unlock();
    }
    adxf->sjFlg = 0;
    ADXCRS_Unlock();

    adxf_PutLog(ADXF_CMD_READ, 1, adxf, nsct, (s32)buf);
    return ret;
}

s32 ADXF_ReadNw(ADXF* adxf, s32 nsct, void* buf) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxf_ReadNw(adxf, nsct, buf);
    ADXCRS_Leave();
    return ret;
}

s32 ADXF_Stop(ADXF* adxf) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxf_Stop(adxf);
    ADXCRS_Leave();
    return ret;
}

/* Destroys the ring of the last read */
static inline void adxf_CloseSj(ADXF* adxf) {
    SJ sj;

    if (adxf->sj != NULL && adxf->sjFlg == 0) {
        if (adxf_ocbi_fg == 1) ADXF_Ocbi(adxf->buf, adxf->bufSize);
        sj = adxf->sj;
        adxf->sj = NULL;
        sj->vtbl->Destroy(sj);
    }
}

s32 adxf_Stop(ADXF* adxf) {
    adxf_PutLog(ADXF_CMD_STOP, 0, adxf, -1, -1);

    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040822);
        return -3;
    }
    if (adxf->stat == ADXF_STAT_STOP) return adxf->pos;
    if (adxf->stat == ADXF_STAT_READEND) {
        adxf->stat = ADXF_STAT_STOP;
        return adxf->pos;
    }
    if (adxf->stm == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040823);
        return -1;
    }

    ADXSTM_Stop(adxf->stm);
    ADXCRS_Lock();
    adxf->rdSct = ADXSTM_Tell(adxf->stm) - adxf->pos;
    adxf_CloseSj(adxf);
    adxf->stat = ADXF_STAT_STOP;
    ADXCRS_Unlock();

    adxf_PutLog(ADXF_CMD_STOP, 1, adxf, -1, -1);
    return adxf->pos;
}

/* Follows the state of the stream */
void adxf_ExecOne(ADXF* adxf) {
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERR) {
        adxf_CloseSj(adxf);
        adxf->stat = ADXF_STAT_ERROR;
        return;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        s8 stat;
        s32 tell;

        if (adxf->fnsct == ADXF_NSCT_ALL && ADXSTM_IsOpened(adxf->stm) != 0 &&
            ADXSTM_GetFileSct(adxf->stm) <= adxf->rdPos) {
            adxf->stat = ADXF_STAT_READEND;
            adxf_CloseSj(adxf);
            return;
        }
        adxf->stat = ADXSTM_GetStat(adxf->stm);
        tell = ADXSTM_Tell(adxf->stm);
        stat = adxf->stat;
        adxf->rdSct = tell - adxf->pos;
        if (stat == ADXF_STAT_READEND || stat == ADXF_STAT_ERROR) {
            adxf->pos += adxf->rdSct;
            adxf_CloseSj(adxf);
        }
    }
    if (adxf->stopReq == 1) {
        if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_STOP) {
            adxf->rdSct = ADXSTM_Tell(adxf->stm) - adxf->pos;
            adxf_CloseSj(adxf);
            adxf->stat = ADXF_STAT_STOP;
            adxf->stopReq = 0;
        }
    }
}

void ADXF_ExecServer(void) {
    s32 i;
    ADXF* adxf;

    ADXCRS_Enter();
    ADXCRS_Lock();
    adxf = adxf_obj;
    for (i = 0; i < ADXF_MAX_HN; i++) {
        if (adxf->used == 1) adxf_ExecOne(adxf);
        adxf++;
    }
    ADXCRS_Unlock();
    ADXCRS_Leave();
}

s32 ADXF_Seek(ADXF* adxf, s32 pos, s32 type) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxf_Seek(adxf, pos, type);
    ADXCRS_Leave();
    return ret;
}

/* Size of a file in sectors, -1 = too large */
static s32 adxf_GetFsizeSct(ADXF* adxf) {
    s32 nsct;

    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040828);
        return -3;
    }
    nsct = adxf->fnsct;
    if (nsct == ADXF_NSCT_ALL) {
        adxf_WaitOpen(adxf);
        adxf->fnsct = (ADXSTM_GetFileLen64(adxf->stm) + (ADXF_SCT_SIZE - 1)) / ADXF_SCT_SIZE;
        nsct = adxf->fnsct;
        if (nsct >= ADXF_NSCT_ALL) nsct = -1;
    }
    return nsct;
}

s32 adxf_Seek(ADXF* adxf, s32 pos, s32 type) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040825);
        return -3;
    }

    adxf_PutLog(ADXF_CMD_SEEK, 0, adxf, pos, type);

    if (adxf->fnsct == ADXF_NSCT_ALL) adxf->fnsct = adxf_GetFsizeSct(adxf);
    if (adxf->stat == ADXF_STAT_READING) adxf_Stop(adxf);

    if (type == ADXF_SEEK_SET) {
        adxf->pos = pos;
    } else if (type == ADXF_SEEK_CUR) {
        adxf->pos = adxf->pos + pos;
    } else if (type == ADXF_SEEK_END) {
        adxf->pos = adxf->fnsct + pos;
    } else {
        ADXERR_CallErrFunc1_(adxf_mes.e9040826);
        return -3;
    }

    if (adxf->pos < 0) {
        adxf->pos = 0;
    } else {
        s32 fnsct = adxf->fnsct;

        if (adxf->pos > fnsct) adxf->pos = fnsct;
    }

    adxf_PutLog(ADXF_CMD_SEEK, 1, adxf, pos, type);
    return adxf->pos;
}

s32 ADXF_GetFsizeSct(ADXF* adxf) {
    s32 nsct;

    ADXCRS_Enter();
    nsct = adxf_GetFsizeSct(adxf);
    ADXCRS_Leave();
    return nsct;
}

s32 ADXF_GetFsizeByte(ADXF* adxf) {
    s32 size;

    ADXCRS_Enter();
    if (adxf == NULL) {
        ADXERR_CallErrFunc1_(adxf_mes.e2005101910);
        size = -3;
    } else {
        s32 len;

        adxf_WaitOpen(adxf);
        len = ADXSTM_GetFileLen(adxf->stm);
        size = -1;
        if (len < 0x7FFFF800) size = len;
    }
    ADXCRS_Leave();
    return size;
}

s32 ADXF_GetNumReqSct(ADXF* adxf) {
    s32 ret;

    ADXCRS_Enter();
    ret = adxf_GetStat(adxf);
    ADXCRS_Leave();
    return ret;
}

s32 adxf_ChkPrmGfr(s32 ptid, s32 flid) {
    ADXF_PTINFO* pt;
    s32 ret = 0;

    if ((u32)ptid > ADXF_MAX_PT - 1) {
        ADXERR_CallErrFunc1_(adxf_mes.e9040828_2);
        ret = -3;
    } else {
        pt = adxf_ptinfo[ptid];
        if (pt == NULL) {
            ADXERR_CallErrFunc1_(adxf_mes.e9040828_2);
            ret = -3;
        } else if (pt->nfile <= 0) {
            ADXERR_CallErrFunc1_(adxf_mes.e2008110501);
            ret = -3;
        } else if (flid < 0 || flid >= pt->nfile) {
            ADXERR_CallErrFunc1_(adxf_mes.e9040828_3);
            ret = -3;
        } else {
            ret = 0;
        }
    }
    return ret;
}

s32 ADXF_GetFnameRangeEx(s32 ptid, s32 flid, char* fname, void** dir, s32* ofst, s32* nsct) {
    s32 ret;
    s32 size;

    ADXCRS_Enter();
    ret = adxf_GetFnameRangeEx(ptid, flid, fname, dir, ofst, nsct, &size);
    ADXCRS_Leave();
    return ret;
}

/* Bytes to sectors, rounded up */
static s32 adxf_ByteToSct(s32 size) {
    s32 nsct = size / ADXF_SCT_SIZE;
    if (size % ADXF_SCT_SIZE > 0) nsct++;
    return nsct;
}

/* Where file `flid` of the archive `ptid` lies */
s32 adxf_GetFnameRangeEx(s32 ptid, s32 flid, char* fname, void** dir, s32* ofst, s32* nsct, s32* size) {
    ADXF_PTINFO* pt;
    s32 sum;
    s32 i;
    s32* byteSize;
    s32 ret = adxf_ChkPrmGfr(ptid, flid);

    if (ret < 0) {
        if (fname != NULL) *fname = '\0';
        *dir = NULL;
        *ofst = -1;
        *nsct = -1;
        *size = -1;
        return ret;
    }
    pt = adxf_ptinfo[ptid];
    if (pt->type == 1) {
        sum = pt->tbl.byte.top / ADXF_SCT_SIZE;
        if (pt->tbl.byte.top % ADXF_SCT_SIZE > 0) sum++;
        byteSize = pt->tbl.byte.size;
        for (i = 0; i < flid; i++) {
            sum += adxf_ByteToSct(byteSize[i]);
        }
        *nsct = adxf_ByteToSct(byteSize[flid]);
        *size = byteSize[flid];
    } else {
        u16* sctSize;

        sum = pt->tbl.sct.top;
        sctSize = pt->tbl.sct.size;
        for (i = 0; i < flid; i++) {
            sum += sctSize[i];
        }
        *nsct = sctSize[flid];
        *size = sctSize[flid] * ADXF_SCT_SIZE;
    }
    if (fname != NULL) CRICRW_Strncpy(fname, 0x100, pt->fname, 0x100);
    *dir = pt->dir;
    *ofst = pt->ofst + sum;
    return ret;
}

char* ADXF_GetFnameFromPt(s32 ptid) {
    char* fname;

    ADXCRS_Enter();
    fname = adxf_ptinfo[ptid]->fname;
    ADXCRS_Leave();
    return fname;
}

/* .bss: defined after the code, so every function addresses these through
 * their own symbol, as retail does.  MWCC emits them in reverse order. */
u8 adxf_ldpt_work[0x2080];
s32 adxf_ldpt_rdsct;
u8* adxf_ldpt_buf;
