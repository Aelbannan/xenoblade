// CriWare Sofdec MPEG video decoder: library work area and handles (mpv_lib.c).

#include <types.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_int.h"

s32 mpvlib_ChkFatal(void);
void mpvlib_InitClip0255(void);

/* Cache line operations. PLAN 17.6 "original-asm SDK/middleware": the compiler has
 * no intrinsic for dcbi and dcbz_l. The operands must be registers. */
#ifdef __MWERKS__
#define MPV_DCBI(adr, ofs)   asm { dcbi adr, ofs }
#define MPV_DCBZ_L(adr, ofs) asm { dcbz_l adr, ofs }
#else
#define MPV_DCBI(adr, ofs)   ((void)(adr), (void)(ofs))
#define MPV_DCBZ_L(adr, ofs) ((void)(adr), (void)(ofs))
#endif

/* Names from the JP map.  Nothing in this build uses the last two and
 * mpvlib_use_lc is only set. */
s32 mpvlib_use_lc;
static const char* cri_verstr_ptr;
MpvLibWork mpvlib_libwork;
u8 mpv_clip_0_255_tbl[0x400];   /* clips -0x180..0x27f to 0..255 */
u8* mpv_clip_0_255_base;        /* entry of 0 */
MpvHn* mpvlib_mpvobj;           /* the handle checked last */
s32 mpvlib_oix;
s32 mpvlib_iix;

const char MPVLIB_version_str[] =
    "\nCRI MPV/WII Ver.2.067 Build:Oct 28 2009 11:37:59\n"
    "\0"
    "Append: MW4302 WII30Jul2008Patch04\n";

/* Defaults of the conditions, with an end mark */
const s32 mpvlib_cond_dfl[MPV_NUM_COND + 1] = {
    0, 1, 1, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x5A5A5A5A,
};

/* Not in the game: stripped by the linker */
void MPV_SetUseLc(s32 flag) {
    mpvlib_use_lc = flag;
}

/* The work area holds the handles and, behind them, the tables */
s32 MPV_Init(s32 hnNum, void* work) {
    s32 err;
    MpvHn* hn;
    register MpvTblWork* tbl;
    u8* hnEnd;
    register u32 ofs;

    cri_verstr_ptr = MPVLIB_version_str;
    err = mpvlib_ChkFatal();
    if (err != 0) {
        if (err == 0xFF03FF05) {
            return err;
        }
        return err;
    }

    hn = (MpvHn*)(((u32)work + 0x1f) & ~0x1f);
    UTY_MemsetDword(hn, 0, (u32)((hnNum << 13) + 0x2000) >> 2);
    hnEnd = (u8*)(hn + hnNum);
    tbl = (MpvTblWork*)(hnEnd + 0x420);
    if (mpvlib_libwork.field_0x48 & 0x10000000) {
        for (ofs = 0; ofs < sizeof(MpvTblWork); ofs += 0x20) {
            MPV_DCBI(tbl, ofs);
            MPV_DCBZ_L(tbl, ofs);
        }
    }
    MEM_Copy(mpvlib_libwork.cond, mpvlib_cond_dfl, sizeof(mpvlib_libwork.cond));
    mpvlib_libwork.hnEnd = hnEnd;
    mpvlib_libwork.tbl = tbl;
    mpvlib_libwork.hnNum = hnNum;
    mpvlib_libwork.hn = hn;
    MPVERR_Init();
    MPVHDEC_Init();
    MPVFRM_Init();
    MPVSL_Init();
    MPVVLC_Init(tbl->vlcTbl, tbl);
    MPVBDEC_Init(tbl);
    MPVUMC_Init();
    MPVCDEC_Init(tbl);
    mpvlib_InitClip0255();
    {
        u8* clip;
        if ((clip = tbl->clipTbl) != NULL) {
            UTY_MemcpyDword(clip, mpv_clip_0_255_tbl, sizeof(mpv_clip_0_255_tbl) / 4);
            mpv_clip_0_255_base = &tbl->clipTbl[0x180];
        }
    }
    {
        s32 n = mpvlib_libwork.hnNum;
        MpvHn* h = mpvlib_libwork.hn;
        while (n-- > 0) {
            h->state = MPV_HN_STATE_FREE;
            h++;
        }
    }
    MPVM2V_Init();
    return 0;
}

s32 mpvlib_ChkFatal(void) {
    s32 endian;
    if (MPVVLC_IsVlcSizErr()) {
        return MPVERR_SetCode(NULL, 0xff03ff03);
    }
    if (MPVDEC_CheckVersion("2.067", 0xdac, 0x80)) {
        return MPVERR_SetCode(NULL, 0xff03ff07);
    }
    if (criware_803A59B0()) {
        return MPVERR_SetCode(NULL, 0xff03ff09);
    }
    /* endianness self-test: on big-endian (target) the first stored byte is 1 */
    endian = 0x01020304;
    if (((u8*)&endian)[0] != 1) {
        /* illegal endianness -- spin forever in an unusable ctr loop */
        for (;;) {
            ((void (*)(void))-1)();
        }
    }
    return 0;
}

void mpvlib_InitClip0255(void) {
    u8* q = mpv_clip_0_255_tbl;
    int i;
    for (i = 0; i < 0x180; i++) {
        *q++ = 0;
    }
    for (i = 0; i < 0x100; i++) {
        *q++ = (u8)i;
    }
    for (i = 0; i < 0x180; i++) {
        *q++ = 0xFF;
    }
    mpv_clip_0_255_base = mpv_clip_0_255_tbl + 0x180;
}

void mpvlib_InitPicAtr(SfdMpvPicAtr* atr) {
    memset(atr, 0, 4);
    atr->width = 0;
    atr->height = 0;
    atr->mbWidth = 0;
    atr->mbHeight = 0;
    atr->rateIndex = 0;
    atr->tempRef = 0;
    atr->type = 0;
    atr->drop = 0;
    atr->hour = 0;
    atr->minute = 0;
    atr->second = 0;
    atr->pict = 0;
    atr->gopNo = 0;
    atr->seqNo = 0;
    atr->picStruct = 3;
    atr->chromaFmt = 1;
    atr->chromaPosX = 1;
    atr->chromaPosY = 1;
    atr->bitRate = 0;
    atr->vbvSize = 0;
    atr->field_0x50 = -1;
    atr->field_0x52 = -1;
    atr->repNum = 0;
    atr->field_0x55 = -1;
    atr->field_0x56 = -1;
    atr->field_0x57 = -1;
    atr->field_0x58 = 0;
    atr->aspect = 1;
    atr->loadIqm = 0;
    atr->field_0x5b = 0;
    atr->field_0x5c = 0;
    atr->field_0x5d = 0xFF;
    atr->field_0x5e = -1;
    atr->field_0x5f = -1;
    atr->field_0x60 = -1;
    atr->field_0x61 = 0;
    atr->field_0x62 = 0xFF;
    atr->field_0x63 = 0xFF;
    atr->field_0x64 = 0xFF;
    atr->refBNo = 0;
}

void MPV_Finish(void) {
    MPVUMC_Finish();
    MPVSL_Finish();
    MPVM2V_Finish();
    {
        u32 flag = mpvlib_libwork.field_0x48;
        register MpvTblWork* tbl = mpvlib_libwork.tbl;
        register u32 ofs;
        if (flag & 0x10000000) {
            for (ofs = 0; ofs < sizeof(MpvTblWork); ofs += 0x20) {
                MPV_DCBI(tbl, ofs);
            }
        }
    }
}

MpvHn* mpvlib_InitHn(MpvHn* hn);

/* name-guess: the search is a function of its own, the way out of its loop
 * goes to the test for NULL in MPV_Create. */
static MpvHn* mpvlib_SearchFreeHn(void) {
    MpvHn* hn = mpvlib_libwork.hn;
    s32 i;

    for (i = 0; i < mpvlib_libwork.hnNum; i++, hn++) {
        if (hn->state == MPV_HN_STATE_FREE) {
            return hn;
        }
    }
    return NULL;
}

MPV MPV_Create(void) {
    register MpvHn* hn = mpvlib_SearchFreeHn();
    register u32 ofs;

    if (hn == NULL) {
        return NULL;
    }
    if (mpvlib_libwork.field_0x48 & 0x10000000) {
        for (ofs = 0; ofs < sizeof(MpvHn); ofs += 0x20) {
            MPV_DCBI(hn, ofs);
            MPV_DCBZ_L(hn, ofs);
        }
    }
    return (MPV)mpvlib_InitHn(hn);
}

MpvHn* mpvlib_InitHn(MpvHn* hn) {
    MpvTblWork* tbl = mpvlib_libwork.tbl;
    s32 i;

    /* The tables start with the first code that is not left to another one */
    hn->runLevel8 = mpvvlc_run_level_8;
    hn->runLevel4 = mpvvlc_run_level_4 - 8;
    hn->runLevel2 = mpvvlc_run_level_2 - 16;
    hn->runLevel1 = mpvvlc_run_level_1 - 16;
    hn->runLevel0a = mpvvlc_run_level_0a;
    hn->runLevel0b = mpvvlc_run_level_0b;
    hn->runLevel0c = mpvvlc_run_level_0c;
    hn->groupTbl = tbl->groupTbl;
    hn->runLevel = tbl->runLevel;
    hn->bitMsk = tbl->bitMsk;
    hn->clipTbl = mpv_clip_0_255_base;
    hn->mcKernel.clip = hn->clipTbl;
    hn->mcKernel.coef = hn->intraWork[0];
    hn->mcKernel.src = hn->mcWork;
    hn->mcKernel.src2 = hn->mcKernel.src + 0x180;
    hn->blkCoef[0] = hn->intraWork[2];
    hn->blkCoef[1] = hn->intraWork[3];
    hn->blkCoef[2] = hn->intraWork[4];
    hn->blkCoef[3] = hn->intraWork[5];
    hn->blkCoef[4] = hn->intraWork[0];
    hn->blkCoef[5] = hn->intraWork[1];
    hn->field_0xb0c = 0;
    MEM_Copy(hn->cfgImg, mpvlib_libwork.cond, sizeof(hn->cfgImg));
    hn->mbCb = NULL;
    hn->mbCbObj = NULL;
    hn->mbCbNum = 0x7FFFFFFF;
    MPVERR_InitErrInf(&hn->errInf);
    MPVCMC_InitObj(hn);
    mpvlib_InitPicAtr(&hn->picAtr);
    hn->field_0xd24 = 0;
    hn->field_0xd28 = 0;
    hn->codecMode = 0;
    hn->stcCode[0] = 0;
    hn->stcCode[1] = 0;
    hn->stcCode[2] = 0;
    hn->idcPrec = 0;
    for (i = 0; i < 4; i++) {
        MPV_SetUsrSj((MPV)hn, i, NULL, NULL, NULL);
    }
    MPV_SetPicUsrBuf((MPV)hn, NULL, 0);
    hn->stopRequest = 0;
    MPVSL_Create(hn);
    hn->m2v = MPVM2V_Create(hn);
    hn->state = MPV_HN_STATE_USED;
    return hn;
}

void MPV_GetDctCnt(MPV mpv, u32* fwd, u32* bwd) {
    MpvHn* hn = (MpvHn*)mpv;
    *fwd = hn->dctCntFwd;
    *bwd = hn->dctCntBwd;
}

s32 MPV_Destroy(MPV mpv) {
    register MpvHn* hn = (MpvHn*)mpv;
    s32 err;

    if (hn == NULL) {
        err = -1;
    } else if (hn->state != MPV_HN_STATE_USED) {
        err = -1;
    } else {
        mpvlib_mpvobj = hn;
        err = 0;
    }
    if (err != 0) {
        return MPVERR_SetCode(NULL, 0xff030201);
    }
    MPVM2V_Destroy(hn);
    MPVSL_Destroy(hn);
    if (mpvlib_libwork.field_0x48 & 0x10000000) {
        register u32 ofs;
        for (ofs = 0; ofs < sizeof(MpvHn); ofs += 0x20) {
            MPV_DCBI(hn, ofs);
        }
    }
    hn->state = MPV_HN_STATE_FREE;
    return 0;
}

/* name-guess: the loop is a function of its own, its variables get their
 * registers before those of MPV_SetCond. */
static void mpvlib_SetCondAll(s32 id, s32 val) {
    s32 n = mpvlib_libwork.hnNum;
    MpvHn* hn = mpvlib_libwork.hn;

    while (n-- > 0) {
        if (hn->state == MPV_HN_STATE_USED) {
            hn->cfgImg[id] = val;
        }
        hn++;
    }
}

s32 MPV_SetCond(MPV mpv, s32 id, s32 val) {
    MpvHn* hn = (MpvHn*)mpv;
    s32* cond;

    if (hn == NULL) {
        mpvlib_SetCondAll(id, val);
        cond = mpvlib_libwork.cond;
    } else {
        s32 err;
        if (hn == NULL) {
            err = -1;
        } else if (hn->state != MPV_HN_STATE_USED) {
            err = -1;
        } else {
            mpvlib_mpvobj = hn;
            err = 0;
        }
        if (err != 0) {
            return MPVERR_SetCode(NULL, 0xff030202);
        }
        cond = hn->cfgImg;
    }
    cond[id] = val;
    MPVM2V_SetCond(hn);
    return 0;
}

s32 MPV_GetCond(MPV mpv, s32 id, s32* val) {
    MpvHn* hn = (MpvHn*)mpv;
    s32* cond;

    if (hn == NULL) {
        cond = mpvlib_libwork.cond;
    } else {
        s32 err;
        if (hn == NULL) {
            err = -1;
        } else if (hn->state != MPV_HN_STATE_USED) {
            err = -1;
        } else {
            mpvlib_mpvobj = hn;
            err = 0;
        }
        if (err != 0) {
            return MPVERR_SetCode(NULL, 0xff030210);
        }
        cond = hn->cfgImg;
    }
    *val = cond[id];
    return 0;
}

/* func is called after every num macroblocks */
void MPV_SetMbCb(MPV mpv, s32 num, void (*func)(void* obj), void* obj) {
    MpvHn* hn = (MpvHn*)mpv;
    hn->mbCbNum = num;
    hn->mbCbObj = obj;
    hn->mbCb = func;
    MPVM2V_SetMbCb(hn, num, func, obj);
}

/* 0 = the handle is in use */
s32 MPVLIB_CheckHn(MpvHn* hn) {
    if (hn == NULL) return -1;
    if (hn->state != MPV_HN_STATE_USED) return -1;
    mpvlib_mpvobj = hn;
    return 0;
}
