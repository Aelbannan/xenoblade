// MPS library: MPEG program stream demuxer handles.
// libs/CriWare/src/sofdec/sfdcore/mps/mps_lib.c
#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mps/mps_types.h"

void UTY_MemsetDword(void* dst, u32 val, u32 num);

#define MPS_ERR_SETERRFN 0xFF020101
#define MPS_ERR_DESTROY  0xFF020103

const char MPSLIB_version_str[] = "\nCRI MPS/WII Ver.2.067 Build:Oct 28 2009 11:37:53\n\0Append: MW4302 WII30Jul2008Patch04\n";

static const char* cri_verstr_ptr = NULL;
MPS_LIBWORK* MPSLIB_libwork = NULL;
MPS_WORK* mpslib_hn_last = NULL;

MPS_WORK* mpslib_InitHn(MPS_WORK* hn);

static inline s32 mpslib_CheckHn(MPS_WORK* hn) {
    if (hn == NULL) return -1;
    if (hn->stat == MPS_STAT_FREE) return -1;
    mpslib_hn_last = hn;
    return 0;
}

static inline void mpslib_SetErrInf(MPS_ERRINF* inf, s32 err) {
    inf->err = err;
    if (err != 0 && inf->fn != NULL) {
        inf->fn(inf->obj, err);
    }
}

static inline s32 mpslib_SetErr(MPS_WORK* hn, s32 err) {
    if (hn == NULL) {
        mpslib_SetErrInf(&MPSLIB_libwork->err, err);
    } else {
        mpslib_SetErrInf(&hn->err, err);
    }
    return err;
}

/* The result is a guess: MPS_Init has the jumps of an if/else with a return whose test the compiler removed. */
static inline s32 mpslib_InitErr(MPS_ERRINF* inf) {
    inf->fn = NULL;
    inf->obj = NULL;
    inf->err = 0;
    return inf->err;
}

static inline void mpslib_InitHnTbl(s32 num) {
    s32 i;
    MPS_WORK* hn;

    hn = MPSLIB_libwork->hn;
    for (i = 0; i < num; i++) {
        hn[i].stat = MPS_STAT_FREE;
    }
}

s32 MPS_Init(s32 num, MPS_LIBWORK* work) {
    union {
        u32 val;
        u8 byte[4];
    } order;
    s32 err;

    cri_verstr_ptr = MPSLIB_version_str;
    /* the library is built for one byte order */
    order.val = 0x01020304;
    if (order.byte[0] != 1) {
        for (;;) ((void (*)(void))-1)();
    }

    MPSLIB_libwork = work;
    UTY_MemsetDword(work, 0, MPS_WORK_SIZE(num) / 4);
    err = mpslib_InitErr(&MPSLIB_libwork->err);
    if (err == 0) {
        MPSLIB_libwork->numHn = num;
        mpslib_InitHnTbl(num);
    } else {
        return err;
    }
    MPSDEC_Init();
    MPSGET_Init();
    return 0;
}

s32 MPS_Destroy(MPS_WORK* hn);

void MPS_Finish(void) {
    MPS_WORK* hn = MPSLIB_libwork->hn;
    s32 i;
    s32 num = MPSLIB_libwork->numHn;

    for (i = 0; i < num; hn++, i++) {
        if (hn->stat != MPS_STAT_FREE) {
            if (mpslib_CheckHn(hn) != 0) {
                mpslib_SetErr(NULL, MPS_ERR_DESTROY);
            } else {
                hn->stat = MPS_STAT_FREE;
            }
        }
    }
    MPSDEC_Finish();
    MPSGET_Finish();
}

s32 MPSLIB_SetErr(MPS_WORK* hn, s32 err) {
    return mpslib_SetErr(hn, err);
}

static inline void mpslib_SetErrFn(MPS_ERRINF* inf, mps_err_fn fn, void* obj) {
    inf->fn = fn;
    inf->obj = obj;
}

s32 MPS_GetErrInf(MPS_WORK* hn, mps_err_fn fn, void* obj) {
    if (hn == NULL) {
        mpslib_SetErrFn(&MPSLIB_libwork->err, fn, obj);
    } else {
        if (mpslib_CheckHn(hn) != 0) {
            return mpslib_SetErr(NULL, MPS_ERR_SETERRFN);
        }
        mpslib_SetErrFn(&hn->err, fn, obj);
    }
    return 0;
}

s32 MPSLIB_CheckHn(MPS_WORK* hn) {
    if (hn == NULL) return -1;
    if (hn->stat == MPS_STAT_FREE) return -1;
    mpslib_hn_last = hn;
    return 0;
}

static inline MPS_WORK* mpslib_SearchFreeHn(void) {
    MPS_WORK* hn = MPSLIB_libwork->hn;
    s32 num = MPSLIB_libwork->numHn;
    s32 i;

    for (i = 0; i < num; i++, hn++) {
        if (hn->stat == MPS_STAT_FREE) return hn;
    }
    return NULL;
}

MPS_WORK* MPS_Create(void) {
    MPS_WORK* hn = mpslib_SearchFreeHn();
    if (hn == NULL) return NULL;
    return mpslib_InitHn(hn);
}

static inline void mpslib_InitSysHd(MPS_SYSHDR* hd) {
    hd->hdr_len = -1;
    hd->rate_bound = -1;
    hd->audio_bound = -1;
    hd->video_bound = -1;
    hd->fixed_flag = -1;
    hd->csps_flag = -1;
    hd->audio_lock = -1;
    hd->video_lock = -1;
}

MPS_WORK* mpslib_InitHn(MPS_WORK* hn) {
    s32 i;

    UTY_MemsetDword((u32*)hn, 0, sizeof(MPS_WORK) / 4);
    hn->stat = MPS_STAT_USED;
    mpslib_InitErr(&hn->err);
    hn->len_bytes = 2;
    hn->pack.scr = -1;
    hn->pack.mpeg1 = -1;
    hn->pack.rate = -1;
    mpslib_InitSysHd(&hn->sys);
    mpslib_InitSysHd(&hn->sys_save[0]);
    mpslib_InitSysHd(&hn->sys_save[1]);
    mpslib_InitSysHd(&hn->sys_save[2]);
    hn->pket.pts = -1;
    hn->pket.dts = -1;
    hn->pket.stream_id = -1;
    hn->pket.type = -1;
    hn->pket.sub = -1;
    hn->pket.length = -1;
    hn->pket.std_buf_size = -1;
    hn->pket.payload = -1;
    hn->field_0xd0 = 0;
    hn->dec_fn = MPSDEC_DecHdMpeg1;
    for (i = 0; i < 3; i++) {
        hn->field_0xd8[i] = 0;
    }
    hn->sys_fn = NULL;
    hn->sys_obj = NULL;
    hn->psmap_fn = NULL;
    hn->psmap_obj = NULL;
    hn->pes_fn = NULL;
    hn->pes_obj = NULL;
    hn->field_0xfc = 0;
    return hn;
}

s32 MPS_Destroy(MPS_WORK* hn) {
    if (mpslib_CheckHn(hn) != 0) {
        return mpslib_SetErr(NULL, MPS_ERR_DESTROY);
    }
    hn->stat = MPS_STAT_FREE;
    return 0;
}
