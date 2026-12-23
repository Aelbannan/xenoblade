// CriWare Sofdec MPEG video decoder: sequence, group and picture headers
// (mpv_hdec.c).

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.h"

/* mpv_bdec.c */
extern s8* mpvbdec_zigzag_idct[3];
extern u8* mpvbdec_dfl_iqm[3];

/* mpv_deli.c */
extern s32 MPV_CheckDelim(const u8* p);
extern u8* MPV_SearchDelim(const u8* p, s32 size, s32 mask);

/* mpv_dec.c */
extern s32 MPVDEC_DecIpicMb(MpvHn* hn, SJ sj);
extern s32 MPVDEC_DecPpicMb(MpvHn* hn, SJ sj);
extern s32 MPVDEC_DecBpicMb(MpvHn* hn, SJ sj);

/* mpv_umc.c */
extern void MPVUMC_Intra(MpvHn* hn);
extern void MPVUMC_Forward(MpvHn* hn);
extern void MPVUMC_Backward(MpvHn* hn);
extern void MPVUMC_BiDirect(MpvHn* hn);
extern void MPVUMC_PpicSkipped(MpvHn* hn, s32 n);
extern void MPVUMC_BpicSkipped(MpvHn* hn, s32 n);

extern s32 MPVLIB_CheckHn(MpvHn* hn);
extern s32 MPVERR_SetCode(MpvHn* hn, u32 code);
extern s32 MPVM2V_DecodePicAtr(MpvHn* hn, SJ sj);
extern void UTY_MemcpyDword(void* dst, const void* src, s32 n);
extern void UTY_MemsetDword(void* dst, u32 val, s32 n);

extern int strncmp(const char* a, const char* b, unsigned long n);
extern int atoi(const char* s);

/* Picture types of the tables below */
#define PIC_I 1
#define PIC_P 2
#define PIC_B 3
#define PIC_D 4
#define PIC_NUM 5

/* Slice decoder for each picture type */
MpvMbsFn const dec_mbs_func[6] = {
    NULL, MPVDEC_DecIpicMb, MPVDEC_DecPpicMb, MPVDEC_DecBpicMb, NULL, NULL,
};

/* Macroblock functions for each picture type.  The first index is
 * MpvHn::cfgImg[6] != 3; the intra table has cfgImg[4] in front of it. */
MpvSkipFn skip_func[2][PIC_NUM] = {0};
MpvMbFn s_mc_intra_func[2][2][PIC_NUM] = {0};
MpvMbFn s_mc_forward_func[2][PIC_NUM] = {0};
MpvMbFn s_mc_backward_func[2][PIC_NUM] = {0};
MpvMbFn s_mc_bidirect_func[2][PIC_NUM] = {0};

s32 mpvhdec_GetCodec(MpvHn* hn, SJCK ck);
s32 mpvhdec_DecShcSj(MpvHn* hn, SJ sj);
s32 mpvhdec_DecGscSj(MpvHn* hn, SJ sj);
s32 mpvhdec_DecPscSj(MpvHn* hn, SJ sj);
s32 mpvhdec_DecEscSj(MpvHn* hn, SJ sj, s32 kind);
s32 mpvhdec_DecUdscSj(MpvHn* hn, SJ sj, s32 kind);
s32 mpvhdec_AnalyUd(MpvHn* hn, const u8* p, s32 size);
s32 mpvhdec_DecSeqUdsc(MpvHn* hn, const u8* p, s32 size);

/* Reader for the headers.  `hi` holds the next bits at its top, `lo` the word
 * after it, `sft` counts the bits already used of `hi` and `ptr` is the word
 * after `lo`.  BITS_START begins behind the 4 bytes of the start code. */
#define BITS_START(p)                                                        \
    do {                                                                     \
        u32* top = (u32*)((u32)(p) & ~3);                                    \
        sft = ((const u8*)(p) - (u8*)top) * 8;                               \
        u32 bits = top[1];                                                   \
        if (sft != 0)                                                        \
            bits <<= sft;                                                    \
        hi = bits;                                                           \
        lo = top[2];                                                         \
        ptr = top + 3;                                                       \
    } while (0)

#define BITS_GET(val, n)                                                     \
    do {                                                                     \
        if (sft >= 32 - (n)) {                                               \
            sft -= 32 - (n);                                                 \
            if (sft != 0) {                                                  \
                hi |= lo >> ((n) - sft);                                     \
                (val) = hi >> (32 - (n));                                    \
                hi = lo << sft;                                              \
            } else {                                                         \
                (val) = hi >> (32 - (n));                                    \
                hi = lo;                                                     \
            }                                                                \
            lo = *ptr++;                                                     \
        } else {                                                             \
            (val) = hi >> (32 - (n));                                        \
            hi <<= (n);                                                      \
            sft += (n);                                                      \
        }                                                                    \
    } while (0)

#define BITS_GET1(val)                                                       \
    do {                                                                     \
        (val) = hi >> 31;                                                    \
        if (sft == 31) {                                                     \
            hi = lo;                                                         \
            lo = *ptr++;                                                     \
            sft = 0;                                                         \
        } else {                                                             \
            hi <<= 1;                                                        \
            sft++;                                                           \
        }                                                                    \
    } while (0)

#define BITS_SKIP(n)                                                         \
    do {                                                                     \
        sft += (n);                                                          \
        if (sft >= 32) {                                                     \
            sft -= 32;                                                       \
            hi = lo << sft;                                                  \
            lo = *ptr++;                                                     \
        } else {                                                             \
            hi <<= (n);                                                      \
        }                                                                    \
    } while (0)

/* First byte that has not been read from */
#define BITS_TELL() ((u8*)ptr + ((sft + 7) >> 3) - 8)

/* Gives the part of hn->ck before `end` back as read, the rest as unread */
#define END_CK(end)                                                          \
    do {                                                                     \
        SJCK rest;                                                           \
        SJ_SplitChunk(&hn->ck, (end) - hn->ck.data, &hn->ck, &rest);         \
        sj->vtbl->PutChunk(sj, SJ_FREE, &hn->ck);                            \
        sj->vtbl->UngetChunk(sj, SJ_DATA, &rest);                            \
    } while (0)

void MPVHDEC_Init(void) {
    memset(skip_func, 0, sizeof(skip_func));
    memset(s_mc_intra_func, 0, sizeof(s_mc_intra_func));
    memset(s_mc_forward_func, 0, sizeof(s_mc_forward_func));
    memset(s_mc_backward_func, 0, sizeof(s_mc_backward_func));
    memset(s_mc_bidirect_func, 0, sizeof(s_mc_bidirect_func));

    skip_func[0][PIC_I] = MPVUMC_PpicSkipped;
    skip_func[0][PIC_P] = MPVUMC_PpicSkipped;
    skip_func[0][PIC_B] = MPVUMC_BpicSkipped;

    s_mc_intra_func[0][0][PIC_I] = MPVUMC_Intra;
    s_mc_intra_func[0][0][PIC_P] = MPVUMC_Intra;
    s_mc_intra_func[0][0][PIC_B] = MPVUMC_Intra;
    s_mc_intra_func[0][0][PIC_D] = MPVUMC_Intra;
    s_mc_intra_func[1][0][PIC_I] = MPVUMC_Intra;
    s_mc_intra_func[1][0][PIC_P] = MPVUMC_Intra;
    s_mc_intra_func[1][0][PIC_B] = MPVUMC_Intra;
    s_mc_intra_func[1][0][PIC_D] = MPVUMC_Intra;

    s_mc_forward_func[0][PIC_P] = MPVUMC_Forward;
    s_mc_forward_func[0][PIC_B] = MPVUMC_Forward;
    s_mc_backward_func[0][PIC_B] = MPVUMC_Backward;
    s_mc_bidirect_func[0][PIC_B] = MPVUMC_BiDirect;
}

void MPV_SetUsrSj(MPV mpv, s32 kind, SJ sj, void (*func)(void* obj, s32 kind), void* obj) {
    MpvHn* hn = (MpvHn*)mpv;

    hn->usrSj[kind].sj = sj;
    hn->usrSj[kind].func = func;
    hn->usrSj[kind].obj = obj;
}

void MPV_SetPicUsrBuf(MPV mpv, u8* buf, s32 bufSiz) {
    MpvHn* hn = (MpvHn*)mpv;

    hn->picUsr = buf;
    hn->picUsrBufSiz = bufSiz;
    hn->picUsrSiz = 0;
}

void MPV_GetPicUsr(MPV mpv, u8** buf, s32* siz) {
    MpvHn* hn = (MpvHn*)mpv;

    if (buf != NULL) {
        *buf = hn->picUsr;
    }
    if (siz != NULL) {
        *siz = hn->picUsrSiz;
    }
}

s32 MPV_DecodePicAtrSj(MPV mpv, SJ sj) {
    MpvHn* hn = (MpvHn*)mpv;
    SJCK ck;
    s32 ret;
    s32 kind;
    s32 delim;

    if (MPVLIB_CheckHn(hn)) {
        return MPVERR_SetCode(NULL, 0xFF03020C);
    }
    hn->picUsrSiz = 0;
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &ck);
    sj->vtbl->UngetChunk(sj, SJ_DATA, &ck);
    if (mpvhdec_GetCodec(hn, ck) == 2) {
        return MPVM2V_DecodePicAtr(hn, sj);
    }

    kind = 0;
    for (;;) {
        ret = MPVHDEC_RecoverSj(hn, -1, sj);
        if (ret != 0) {
            return MPVERR_SetCode(hn, ret);
        }
        sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &ck);
        sj->vtbl->UngetChunk(sj, SJ_DATA, &ck);
        delim = (ck.len < 4) ? 0 : MPV_CheckDelim(ck.data);
        if (delim == 0 || (delim & 3) != 0) {
            break;
        }
        if (delim & 0x80) {
            ret = -2;
            break;
        }
        switch (delim) {
        case 0x40:
            kind = 0x40;
            mpvhdec_DecShcSj(hn, sj);
            break;
        case 8:
            kind = 8;
            mpvhdec_DecGscSj(hn, sj);
            break;
        case 4:
            kind = 4;
            mpvhdec_DecPscSj(hn, sj);
            break;
        case 0x10:
            mpvhdec_DecEscSj(hn, sj, kind);
            break;
        case 0x20:
            mpvhdec_DecUdscSj(hn, sj, kind);
            break;
        }
    }
    return ret;
}

s32 MPV_DecodePicAtr(MPV mpv, SJCK* ck, s32* nbyte) {
    s32 ret;
    SJ sj;

    sj = SJMEM_Create(ck->data, ck->len);
    if (sj == NULL) {
        return -1;
    }
    ret = MPV_DecodePicAtrSj(mpv, sj);
    *nbyte = ck->len - sj->vtbl->GetNumData(sj, SJ_DATA);
    sj->vtbl->Destroy(sj);
    return ret;
}

/* 1 = MPEG-1, 2 = MPEG-2 (an extension follows the sequence header) */
s32 mpvhdec_GetCodec(MpvHn* hn, SJCK ck) {
    u8* p;
    s32 delim;

    if (hn->codecMode != 0) {
        return hn->codecMode;
    }
    p = MPV_SearchDelim(ck.data, ck.len, 0x40);
    if (p == NULL) {
        return hn->codecMode;
    }
    p += 4;
    p = MPV_SearchDelim(p, ck.len - (p - ck.data), -1);
    if (p == NULL) {
        return hn->codecMode;
    }
    delim = MPV_CheckDelim(p);
    if (delim & 0x10) {
        hn->codecMode = 2;
    } else if (delim != 0) {
        hn->codecMode = 1;
    }
    return hn->codecMode;
}

/* Sequence header */
s32 mpvhdec_DecShcSj(MpvHn* hn, SJ sj) {
    u32 lo;
    s32 sft;
    u32 hi;
    u32* ptr;
    s32 i;
    u32 val;

    hn->usrKind = MPV_USR_SEQ;
    hn->stcCode[0] = 0;
    hn->idcPrec = 0;
    hn->zigzag = mpvbdec_zigzag_idct[2];
    hn->picAtr.field_0x34++;
    hn->refCnt = 0;
    hn->bCnt = 0;
    hn->picAtr.field_0x68 = 0;
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &hn->ck);

    BITS_START(hn->ck.data);
    BITS_GET(hn->picAtr.width, 12);
    BITS_GET(hn->picAtr.height, 12);
    BITS_GET(hn->aspect, 4);
    BITS_GET(val, 4);
    hn->picAtr.rateIndex = val;
    BITS_GET(hn->bitRate, 18);
    BITS_SKIP(1);
    BITS_GET(hn->vbvSize, 10);
    BITS_GET1(hn->loadIqm); /* constrained_parameters_flag */
    BITS_GET1(val);
    if (val != 0) {
        for (i = 0; i < 64; i++) {
            BITS_GET(val, 8);
            hn->iqm[hn->zigzag[i]] = val;
        }
    } else {
        UTY_MemcpyDword(hn->iqm, mpvbdec_dfl_iqm[2], 16);
    }
    BITS_GET1(val);
    if (val != 0) {
        for (i = 0; i < 64; i++) {
            BITS_GET(val, 8);
            hn->niqm[hn->zigzag[i]] = val;
        }
    } else {
        UTY_MemsetDword(hn->niqm, 0x10101010, 16);
    }

    hn->picAtr.mbWidth = (hn->picAtr.width + 15) >> 4;
    hn->picAtr.mbHeight = (hn->picAtr.height + 15) >> 4;
    hn->mbLast = hn->picAtr.mbHeight * hn->picAtr.mbWidth - 1;
    hn->picAtr.field_0x48 = hn->bitRate;
    hn->picAtr.field_0x4c = hn->vbvSize;
    hn->picAtr.field_0x59 = hn->aspect;
    hn->picAtr.field_0x5a = hn->loadIqm;

    END_CK(BITS_TELL());
    return 0;
}

/* Group of pictures header */
s32 mpvhdec_DecGscSj(MpvHn* hn, SJ sj) {
    u32 lo;
    s32 sft;
    u32 hi;
    u32* ptr;
    u32 time;

    hn->usrKind = MPV_USR_GOP;
    hn->picAtr.field_0x30++;
    hn->refCnt = 0;
    hn->bCnt = 0;
    hn->picAtr.field_0x68 = 0;
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &hn->ck);

    BITS_START(hn->ck.data);
    BITS_GET(time, 25);
    hn->picAtr.pict = time & 0x3F;
    time >>= 6;
    hn->picAtr.second = time & 0x3F;
    time >>= 7;
    hn->picAtr.minute = time & 0x3F;
    time >>= 6;
    hn->picAtr.hour = time & 0x1F;
    time >>= 5;
    hn->picAtr.drop = time;
    BITS_GET1(hn->closedGop);
    BITS_GET1(hn->brokenLink);

    END_CK(BITS_TELL());
    return 0;
}

/* Picture header */
s32 mpvhdec_DecPscSj(MpvHn* hn, SJ sj) {
    u32 lo;
    s32 sft;
    u32 hi;
    u32* ptr;
    u32 val;
    s32 type;
    s32 tbl;
    s32 blkCfg;

    hn->usrKind = MPV_USR_PIC;
    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &hn->ck);

    BITS_START(hn->ck.data);
    BITS_GET(hn->picAtr.tempRef, 10);
    BITS_GET(val, 3);
    hn->picAtr.type = val;
    BITS_GET(hn->vbvDelay, 16);
    type = hn->picAtr.type;
    if (type == PIC_I || type == PIC_P) {
        hn->refCnt++;
        hn->bCnt = 0;
        hn->picAtr.field_0x68 = hn->refCnt << 16;
    } else {
        hn->bCnt++;
        hn->picAtr.field_0x68 = (hn->refCnt - 1) << 16 | hn->bCnt;
    }
    if (type == PIC_P || type == PIC_B) {
        BITS_GET1(hn->fwdMv.fullPel);
        BITS_GET(val, 3);
        hn->fwdMv.rSize = --val;
        hn->fwdMv.rShift = 27 - val;
        hn->fwdMv.f = 1 << val;
    }
    if (type == PIC_B) {
        BITS_GET1(hn->backMv.fullPel);
        BITS_GET(val, 3);
        hn->backMv.rSize = --val;
        hn->backMv.rShift = 27 - val;
        hn->backMv.f = 1 << val;
    }

    blkCfg = hn->cfgImg[4];
    tbl = hn->cfgImg[6] != 3;
    hn->mbsFunc = dec_mbs_func[type];
    hn->skipFunc = skip_func[tbl][type];
    hn->intraFunc = s_mc_intra_func[blkCfg][tbl][type];
    hn->mcFunc[MPV_MC_BACKWARD] = s_mc_backward_func[tbl][type];
    hn->mcFunc[MPV_MC_FORWARD] = s_mc_forward_func[tbl][type];
    hn->mcFunc[MPV_MC_BIDIRECT] = s_mc_bidirect_func[tbl][type];
    hn->mcFunc[MPV_MC_LAST] = hn->mcFunc[MPV_MC_FORWARD];

    /* extra_information_picture */
    for (;;) {
        val = hi >> 31;
        if (val == 0) {
            BITS_SKIP(1);
            break;
        }
        BITS_SKIP(9);
        if (hn->ck.len <= BITS_TELL() - hn->ck.data) {
            return -3;
        }
    }

    END_CK(BITS_TELL());
    return 0;
}

/* Extension */
s32 mpvhdec_DecEscSj(MpvHn* hn, SJ sj, s32 kind) {
    u32 lo;
    s32 sft;
    u32 hi;
    u32* ptr;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &hn->ck);
    BITS_START(hn->ck.data);
    END_CK(BITS_TELL());
    MPV_GoNextDelimSj(sj);
    return 0;
}

/* User data */
s32 mpvhdec_DecUdscSj(MpvHn* hn, SJ sj, s32 kind) {
    u32 lo;
    s32 sft;
    u32 hi;
    u32* ptr;
    s32 ret;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &hn->ck);
    BITS_START(hn->ck.data);
    ret = mpvhdec_AnalyUd(hn, hn->ck.data, hn->ck.len);
    END_CK(BITS_TELL());
    MPV_GoNextDelimSj(sj);
    return ret;
}

s32 mpvhdec_AnalyUd(MpvHn* hn, const u8* p, s32 size) {
    s32 found;
    s32 ret = 0;
    s32 kind = hn->usrKind;
    s32 i;
    SJ sj;

    found = 0;
    for (i = 4; i < size - 3; i++) {
        if (MPV_CheckDelim(p + i) != 0) {
            break;
        }
    }
    if (i == size - 3) {
        found = -1;
    }

    if (kind == MPV_USR_SEQ) {
        ret = mpvhdec_DecSeqUdsc(hn, p, i);
    }

    sj = hn->usrSj[kind].sj;
    if (sj != NULL) {
        SJCK ck;
        SJCK ck2;

        sj->vtbl->GetChunk(sj, SJ_FREE, i, &ck);
        memcpy(ck.data, p, ck.len);
        sj->vtbl->PutChunk(sj, SJ_DATA, &ck);
        if (ck.len < i) {
            sj->vtbl->GetChunk(sj, SJ_FREE, i - ck.len, &ck2);
            memcpy(ck2.data, p + ck.len, ck2.len);
            sj->vtbl->PutChunk(sj, SJ_DATA, &ck2);
        }
        if (hn->usrSj[kind].func != NULL) {
            hn->usrSj[kind].func(hn->usrSj[kind].obj, kind);
        }
    }

    if (kind == MPV_USR_PIC && hn->picUsr != NULL) {
        s32 n = hn->picUsrBufSiz;
        if (i < n) {
            n = i;
        }
        hn->picUsrSiz = n;
        memcpy(hn->picUsr, p, n);
    }
    if (ret != 0) {
        found = ret;
    }
    return found;
}

s32 mpvhdec_DecSeqUdsc(MpvHn* hn, const u8* p, s32 size) {
    s32 ret = 0;
    s32 i = 0;

    while (i < size - 4) {
        if (strncmp((const char*)(p + i + 4), "IDCPREC", 7) == 0) {
            if (atoi((const char*)(p + i + 4) + 16) == 0) {
                hn->idcPrec = 0;
            } else {
                hn->idcPrec = 3;
            }
        }
        if (strncmp((const char*)(p + i + 4), "STCCODE", 7) == 0) {
            hn->stcCode[0] = atoi((const char*)(p + i + 4) + 16);
            hn->stcCode[1] = atoi((const char*)(p + i + 4) + 24);
            hn->stcCode[2] = atoi((const char*)(p + i + 4) + 32);
        }
        if (MPV_CheckDelim(p + i + 4) == 0) {
            i++;
        } else {
            break;
        }
    }
    if (hn->stcCode[0] == 8) {
        ret = -1;
    }
    if (hn->stcCode[0] == 9) {
        ret = -1;
    }
    return ret;
}

/* Throws away the data in front of the next delimiter and returns it */
s32 MPV_GoNextDelimSj(SJ sj) {
    SJCK ck;
    SJCK rest;
    u8* p;
    s32 delim;

    for (;;) {
        sj->vtbl->GetChunk(sj, SJ_DATA, 0x7FFFFFFF, &ck);
        if (ck.len < 4) {
            sj->vtbl->UngetChunk(sj, SJ_DATA, &ck);
            delim = 0;
            break;
        }
        p = MPV_SearchDelim(ck.data, ck.len, -1);
        if (p == NULL) {
            SJ_SplitChunk(&ck, ck.len - 3, &ck, &rest);
            sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
            sj->vtbl->UngetChunk(sj, SJ_DATA, &rest);
        } else {
            delim = MPV_CheckDelim(p);
            SJ_SplitChunk(&ck, p - ck.data, &ck, &rest);
            sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
            sj->vtbl->UngetChunk(sj, SJ_DATA, &rest);
            break;
        }
    }
    return delim;
}

/* After an error, goes on to the next delimiter that is in `mask` */
s32 MPVHDEC_RecoverSj(MpvHn* hn, s32 mask, SJ sj) {
    s32 cfg = hn->cfgImg[1];
    SJCK ck;
    s32 ret;
    s32 delim;

    if (hn->field_0xd24 != 0) {
        hn->field_0xd24 = 0;
        hn->field_0xd28++;
        hn->field_0xbe8++;
        if (cfg == 0) {
            return -2;
        }
        hn->field_0xbec++;
    }
    ret = -3;
    if (cfg == 0) {
        ret = -2;
    }
    for (;;) {
        delim = MPV_GoNextDelimSj(sj);
        if (delim == 0) {
            break;
        }
        if (delim & mask) {
            ret = 0;
            break;
        }
        sj->vtbl->GetChunk(sj, SJ_DATA, 4, &ck);
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
        if (ck.len != 4) {
            break;
        }
    }
    return ret;
}

/* Moves up to nbyte bytes from one line of the stream joint to the other */
s32 MPV_MoveChunk(SJ sj, s32 id, s32 nbyte) {
    SJCK ck;
    s32 dst = (id == SJ_FREE) ? SJ_DATA : SJ_FREE;

    sj->vtbl->GetChunk(sj, id, nbyte, &ck);
    sj->vtbl->PutChunk(sj, dst, &ck);
    return ck.len;
}
