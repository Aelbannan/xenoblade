// Decompiled CriWare sfd_mps TU - high-level C reconstruction
// Matches retail assembly at 0x803C3798..0x803C570C

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_pts.h"

int SFD_SetElementOutSj(SfdHandle* self, s32 idx, SJ sj, void (*notify)(void* arg, s32 stmId), void* notifyArg);
int SFMPS_Init(void);
int SFMPS_Finish(void);
s32 SFMPS_ExecServer(SfdHandle* self);
int sfmps_DecodeSomeUnit(SfdHandle* self);
int criware_803C1490(SfdHandle* self, u8** adr, s32* size, s32 unused, s32* total);
int sfmps_DecodeOneUnit(SfdHandle* self, u8* buf, s32 size, s32* out_size, s32* out_flag, s32 a5);
void sfmps_pesfn(SfdHandle* self, u8 stream_kind, s32 arg3, s32 arg4);
void sfmps_SkipNext(SfdHandle* self, u8* buf, s32 size, s32* out_size);
int sfmps_CopyPketData(SfdHandle* self, u8* buf, s32 size, s32* out_size, s32* out_flag);
int sfmps_CopyAudio(SfdHandle* self, s32 stream_kind, u8* buf, s32 size, s64 pts);
int sfmps_CopyVideo(SfdHandle* self, s32 stream_kind, u8* buf, s32 size, s64 pts);
int sfmps_CopyPrvate(SfdHandle* self, s32 kind, u8* buf, s32 size);
int sfmps_CopyUsrSj(SfdHandle* self, s32 ch, u8* buf, s32 size);
int sfmps_CopyPadding(void);
int sfmps_CopyDstBuft(SfdHandle* self, s32 stream_kind, u8* buf, s32 size, s64 pts);
int sfmps_ChkSupply(SfdHandle* self, u8* buf, s32 size, s32 a5);
void sfmps_GetStmNum(SfdHandle* self, s32* out_a, s32* out_b);
void sfmps_SetMvInf(SfdHandle* self);
void sfmps_SetMpsHd(SfdHandle* self);
void sfmps_SetMpsRaw(SfdHandle* self, MPS_WORK* mps_work, u8* buf, s32 size);
s32 SFMPS_Create(SfdHandle* self);
void sfmps_InitInf(SfdMps* inf);
s32 sfmps_ErrFn(SfdHandle* h, u32 err_code);
int SFMPS_Destroy(SfdHandle* self);
int SFMPS_Seek(SfdHandle* self);

// External symbols
extern SfdTraceCtx* gpSfdCoreTraceCb;
extern SfdTrcRec sTraceSfmpsExecServer;
extern u32 sfd_mps_underrun_count;
extern u8 sfmps_work_buf[];
typedef int (*SfmpsCopyPketFn)(); /* name-guess */
extern const SfmpsCopyPketFn sfmps_CopyPketFn[4];
extern s32 (*SFPLY_SetPtsInfo)(SfdPtsBlk* blk, SfdPtsInf* inf);

// External function declarations
s32 SFLIB_CheckHn(SfdHandle* h);
s32 SFLIB_SetErr(SfdHandle* h, u32 err_code);
// 4-byte wrapper thunk at .text:0x803C34F8 that SFMPS_Init's error path
// calls (retail symbol fn_803C34F8; SFLIB_SetErr proper sits at +4).
extern s32 fn_803C34F8(SfdHandle* h, u32 err_code);
void SFSET_SetCond(void* self, u32 idx, u32 val);
u32 SFSET_GetCond(void* self, u32 idx);

void SFTRN_SetTermFlg(void* self, u32 idx, u32 val);
s32 SFCON_IsEndcodeSkip(void* h);
s32 SFCON_IsSystemEndcodeSkip(void* h);
s32 SFHDS_SetHdr(void* self, s32 kind, void* buf, s32 size, void* out);
void SFHDS_ReprocessHdr(void* self);
void MEM_Copy(void* dst, const void* src, u32 size);

MPS_WORK* MPS_Create(void);
s32 MPS_Destroy(MPS_WORK* mps);
int MPS_Init(int max_streams, void* work_buf);
void MPS_Finish(void);
void MPS_SetSystemFn(MPS_WORK* mps, void* fn, void* arg);
void MPS_SetPsMapFn(MPS_WORK* mps, void* fn, void* arg);
void MPS_SetPesFn(MPS_WORK* mps, void* pes_fn, void* pes_obj);
int MPS_DecHd(MPS_WORK* mps, u8* buf, int size, int* out_size, int* out_flag);
int MPS_CheckDelim(const u8* buf);
s32 MPS_GetPketHd(MPS_WORK* mps, MPS_PKETHD* hd);
s32 MPS_GetSysHd(MPS_WORK* mps, MPS_SYSHDR* hd, u32 index);
s32 MPS_GetPackHd(MPS_WORK* mps, MPS_PACKHD* hd);
s32 MPS_GetLastSysHd(MPS_WORK* mps, MPS_SYSHDR* hd);
int MPS_GetErrInf(MPS_WORK* mps, void* cb, void* arg);

int SFD_SetElementOutSj(SfdHandle* self, s32 idx, SJ sj, void (*notify)(void* arg, s32 stmId), void* notifyArg) {
    SfdMps* mps;

    if (SFLIB_CheckHn(self)) {
        return SFLIB_SetErr(NULL, 0xff000171);
    }
    if ((u32)(idx - 0xbc) > 0x43) {
        return 0;
    }
    mps = self->trn[1].hdr;
    mps->notify = notify;
    mps->notifyArg = notifyArg;
    mps->sjOut[idx - 0xbc] = sj;
    return 0;
}

int SFMPS_Init(void) {
    int ret = MPS_Init(8, sfmps_work_buf);
    if (ret) {
        return fn_803C34F8(NULL, 0xff000d01);
    }
    sfd_mps_underrun_count = 0;
    return 0;
}

int SFMPS_Finish(void) {
    MPS_Finish();
    return 0;
}

/* Server tick: notify callback head/tail, terminate-flag gate, decode pass,
   then (once stream counts are known) buffer-prep bookkeeping and the two
auto-clear cond conditions. */
s32 SFMPS_ExecServer(SfdHandle* self) {
    s32 flg;
    s32 ret;
    SfdMps* sub;

    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfmpsExecServer.entry.args[0].value = self;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfmpsExecServer.entry);
    }

    /* all three ring buffers terminated? */
    flg = 1;
    if (self->trn[1].vidIdx != 8)
        flg = SFBUF_GetTermFlg(self, self->trn[1].vidIdx) & 1;
    if (self->trn[1].termIdx != 8)
        flg = flg & SFBUF_GetTermFlg(self, self->trn[1].termIdx);
    if (self->trn[1].usrIdx != 8)
        flg = flg & SFBUF_GetTermFlg(self, self->trn[1].usrIdx);

    if (flg == 1) {
        ret = 0;
    } else {
        sub = self->trn[1].hdr;
        MPS_SetSystemFn(sub->mps,
                        self->field_0x0d44,
                        self->field_0x0d48);
        ret = sfmps_DecodeSomeUnit(self);

        if (self->errorState == 2) {
            s32 num_a, num_b;
            sfmps_GetStmNum(self, &num_a, &num_b);

            /* any ring prepared? */
            flg = 0;
            if (self->trn[1].vidIdx != 8)
                flg = SFBUF_GetPrepFlg(self, self->trn[1].vidIdx);
            if (self->trn[1].termIdx != 8)
                flg = flg | SFBUF_GetPrepFlg(self, self->trn[1].termIdx);
            if (self->trn[1].usrIdx != 8)
                flg = flg | SFBUF_GetPrepFlg(self, self->trn[1].usrIdx);

            if (flg != 1) {
                /* input ring caught up to the decode watermark -> mark all
                   rings prepared; watermark = clamp(f8, fallbacks, max).
                   The current-ring index is re-read after each call. */
                if (SFBUF_GetPrepFlg(self, self->trn[1].bufIdx) == 1) {
                    SfdBuf* rec = &self->buf[self->trn[1].bufIdx];
                    s32 lim = self->field_0x0008;
                    s32 maxb = (s32)self->cond[22];

                    if (lim <= 0) lim = rec->u.ring.sup.size;
                    if (lim <= 0) lim = maxb;
                    if (lim < maxb) maxb = lim;

                    if (SFBUF_GetWTot(self, 0) >= maxb) {
                        if (self->trn[1].vidIdx != 8)
                            SFBUF_SetPrepFlg(self, self->trn[1].vidIdx, 1);
                        if (self->trn[1].termIdx != 8)
                            SFBUF_SetPrepFlg(self, self->trn[1].termIdx, 1);
                        if (self->trn[1].usrIdx != 8)
                            SFBUF_SetPrepFlg(self, self->trn[1].usrIdx, 1);
                    }
                }
            }

            sfmps_SetMvInf(self);

            sub = self->trn[1].hdr;

            /* video stream fully read and transferred -> clear cond 6 */
            if (SFSET_GetCond(self, 6) != 0) {
                if (SFSET_GetCond(self, 0x50) != 0) {
                    if (SFBUF_GetWTot(self, 2) == 0) {
                        if (SFTRN_GetPrepFlg(self, 6) != 0) {
                            SFSET_SetCond(self, 6, 0);
                        }
                    }
                }
            }

            /* audio stream fully read and transferred -> clear cond 5 */
            if (SFSET_GetCond(self, 5) != 0) {
                if (SFSET_GetCond(self, 0x4f) != 0) {
                    if (SFBUF_GetWTot(self, 1) == 0) {
                        if (sub->field_0x004 == 0) {
                            if (SFTRN_GetPrepFlg(self, 7) != 0) {
                                SFSET_SetCond(self, 5, 0);
                            }
                        }
                    }
                }
            }

            sfmps_SetMpsHd(self);
        }
    }

    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfmpsExecServer.exit.args[0].value = &self->supplied;
        sTraceSfmpsExecServer.exit.args[1].value = &self->consumed;
        sTraceSfmpsExecServer.exit.args[2].value = &self->discarded;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfmpsExecServer.exit);
    }

    return ret;
}

static s32 sfmps_AddRead(SfdHandle* sfd, s32 add_size) {
    s32 ret = SFBUF_RingAddRead(sfd, sfd->trn[1].bufIdx, add_size);
    if (ret != 0)
        return ret;
    sfd->writeTotal += add_size;
    return 0;
}

int sfmps_DecodeSomeUnit(SfdHandle* self) {
    int ret = 0;
    s32 limit = self->field_0x002c;
    s32 cond_val = SFSET_GetCond(self, 0x4b);
    s32 total = 0;
    u8* read_adr;
    s32 data_size, out_size, dummy, out_flag;
    u32 flow_w, flow_r;
    s32 add_size;

    for (;;) {
        if (self->field_0x0070 != 0)
            break;

        ret = criware_803C1490(self, &read_adr, &data_size, limit, &dummy);
        if (ret != 0) break;

        ret = sfmps_DecodeOneUnit(self, read_adr, data_size, &out_size, &out_flag, dummy);
        if (ret != 0) break;

        /* 64-byte-read and 64-byte-skip counters are hi/lo pairs */
        self->consumed += out_size;
        self->discarded += out_flag;

        if (out_size == 0)
            break;

        ret = sfmps_AddRead(self, out_size);
        if (ret != 0)
            break;
        total += out_size + out_flag;
        if (cond_val != -1)
            if (total >= cond_val)
                break;
    }

    SFBUF_GetFlowCnt(self->buf[0].u.ring.sup.sj, &flow_r, &flow_w);
    self->supplied = SFBUF_UpdateFlowCnt((u32)(self->supplied >> 32), (u32)self->supplied, flow_r);

    return ret;
}

int criware_803C1490(SfdHandle* self, u8** adr, s32* size, s32 unused, s32* total) {
    s32 ret;
    s32 bufIdx = self->trn[1].bufIdx;
    s32 len;
    SfdRingInf inf;

    *adr = NULL;
    *size = 0;
    *total = 0;
    ret = SFBUF_RingGetRead(self, bufIdx, &inf);
    if (ret != 0)
        return ret;

    *adr = inf.ck[0].data;
    *size = inf.ck[0].len;
    *total = inf.ck[0].len + inf.ck[1].len;

    /* report every 0x800-byte sector the demuxer reaches */
    len = *size;
    if (len >= 0x800 && *adr != self->notifyAddr && (self->writeTotal & 0x7ff) == 0) {
        void (*notify)(void* arg, u8* adr, s32 size) = self->writeNotify;
        void* arg = self->writeNotifyArg;

        if (notify != NULL)
            notify(arg, *adr, len);
        self->notifyAddr = *adr;
    }
    return 0;
}

void criware_803C1570(SfdHandle* self, void (*notify)(void* arg, u8* adr, s32 size), void* arg) {
    if (self == NULL) return;
    self->writeNotify = notify;
    self->writeNotifyArg = arg;
}

int sfmps_DecodeOneUnit(SfdHandle* self, u8* buf, s32 size, s32* out_size, s32* out_flag, s32 a5) {
    int ret = 0;
    SfdMps* mps_sub;
    MPS_WORK* mps_work;
    int has_delim;
    int flags2;
    int flags;
    int cond_val;

    *out_size = 0;
    *out_flag = 0;

    mps_sub = self->trn[1].hdr;
    mps_work = mps_sub->mps;

    if (!sfmps_ChkSupply(self, buf, size, a5))
        return 0;

    has_delim = (size >= 4) ? MPS_CheckDelim(buf) : 0;

    MPS_SetPsMapFn(mps_work, self->field_0x0d4c, self->field_0x0d50);

    if (self->usrPesFn != 0) {
        MPS_SetPesFn(mps_work, sfmps_pesfn, self);
    } else {
        MPS_SetPesFn(mps_work, NULL, NULL);
    }

    if (MPS_DecHd(mps_work, buf, size, &flags, &flags2)) {
        ret = SFLIB_SetErr(self, 0xff000d03);
    }

    if (flags2 & 0x20000) {
        sfmps_SetMpsRaw(self, mps_work, buf, size);
    }

    cond_val = SFSET_GetCond(self, 0x56);
    if (self->writeNotify != 0)
        cond_val = 0x800;

    /* endcode flag check is an exact equality test against 0x80000;
       whole dispatch is one if/else chain so all exits share one tail */
    if ((flags2 == 0x80000) && SFCON_IsEndcodeSkip(self)) {
        /* counter bumped through a fresh re-read of the mps handle */
        ((SfdMps*)self->trn[1].hdr)->endcodeCnt += 1;
        *out_size = cond_val;
        mps_sub->pketPos = cond_val;
    } else if ((flags2 == 0x80000) && SFCON_IsSystemEndcodeSkip(self)) {
        *out_size = cond_val;
        mps_sub->pketPos = cond_val;
    } else if (!has_delim) {
        s32 skip_cnt;
        s32 hdr_size;
        sfmps_SkipNext(self, buf, size, out_flag);
        *out_size = *out_flag;
        skip_cnt = *out_flag;
        if (skip_cnt > 0) {
            /* current packet offset kept as an anonymous CSE'd temp */
            if (mps_sub->pketPos >= 0) {
                hdr_size = self->field_0x002c;
                if (mps_sub->pketPos >= hdr_size) {
                    mps_sub->pketPos = mps_sub->pketPos + skip_cnt;
                } else if (mps_sub->pketPos + skip_cnt > hdr_size) {
                    *out_flag = skip_cnt - (hdr_size - mps_sub->pketPos);
                    mps_sub->pketPos = self->field_0x002c + *out_flag;
                } else {
                    mps_sub->pketPos = mps_sub->pketPos + skip_cnt;
                    *out_flag = 0;
                }
            }
        }
    } else if (!(flags2 & 0x40000)) {
        int term;
        if (SFBUF_GetTermFlg(self, self->trn[1].bufIdx) == 1) {
            SFTRN_SetTermFlg(self, 1, 1);
            if (self->trn[1].vidIdx != 8)
                SFBUF_SetTermFlg(self, self->trn[1].vidIdx, 1);
            if (self->trn[1].termIdx != 8)
                SFBUF_SetTermFlg(self, self->trn[1].termIdx, 1);
            if (self->trn[1].usrIdx != 8)
                SFBUF_SetTermFlg(self, self->trn[1].usrIdx, 1);
            term = 1;
        } else {
            term = 0;
        }
        if (term == 0 && size > self->field_0x002c) {
            if (flags > 0) {
                *out_size = flags;
                *out_flag = flags;
            } else {
                *out_size = 1;
                *out_flag = 1;
            }
        }
    } else {
        /* packet copy: 4th arg gets header-consumed count, 5th arg a status */
        s32 pket_size;
        s32 pket_stat;
        ret = sfmps_CopyPketData(self, buf + flags, size - flags, &pket_size, &pket_stat);
        if (pket_stat == 1) {
            *out_size = flags + pket_size;
        }
        mps_sub->pketPos = -1;
    }

    return ret;
}

// FULL_MATCH 100% (Wii/1.1, c99).
// lwz r5,2468) before both stores, s0 first. 14+ shapes probed without
// volatile: locals reverse BOTH load order (s1,s0) AND store order ([0],[1]);
// inline stores interleave load-store-load-store. KEY LEVER: volatile on the
// pair of reads forces MWCC to keep BOTH loads in source order (s0 first) and
// hoist them ahead of the stores -- byte-identical to retail. (Volatile is
// safe here: self+0x9a0/0x9a4 are state fields read once; no aliasing in scope.)
void sfmps_pesfn(SfdHandle* self, u8 stream_kind, s32 arg3, s32 arg4) {
    void (*cb)(s32, void*, s32, s32);
    struct {
        u8 kind;         /* sp+8  */
        u32 pad;         /* sp+0xc */
        s32 args[2];     /* sp+0x10 */
        s32 stm_info[2]; /* sp+0x18 */
    } inf;
    cb = self->usrPesFn;
    if (cb == NULL) return;
    inf.kind = stream_kind;
    inf.args[1] = arg4;
    inf.args[0] = arg3;
    // consumed is the SFD server-thread byte snapshot (genuinely shared); the
    // raw half reads keep the qualifier at the use because declaring the field
    // volatile in sfd_types.h is a library-wide header change.
    s32 st0 = *(volatile s32*)&self->consumed;  // volatile-ok: server-thread snapshot
    s32 st1 = *((volatile s32*)&self->consumed + 1);  // volatile-ok: server-thread snapshot
    inf.stm_info[1] = st1;
    inf.stm_info[0] = st0;
    cb(self->usrPesFnArg, &inf, st1, arg4);
}

/* Whether the first size bytes are all zero */
static s32 sfmps_IsZero(const s8* p, s32 size) {
    s32 i;

    for (i = 0; i < size; i++) {
        if (*p++ != 0) {
            return 0;
        }
    }
    return 1;
}

/* Whether buf + size is the end of the memory the input joint reads from */
static s32 sfmps_IsBufEnd(SfdHandle* self, u8* buf, s32 size) {
    SfdSupplySj* sup = &self->buf[self->trn[1].bufIdx].u.ring.sup;

    if (sup->type == SFD_SJ_RBF && (sup->extra != 0 || sup->field_0x14 != 0)) {
        return 0;
    }
    return buf + size == sup->base + sup->size;
}

void sfmps_SkipNext(SfdHandle* self, u8* buf, s32 size, s32* out_size) {
    s32 skip;
    s32 packSize;

    *out_size = 0;
    packSize = self->field_0x002c;
    if (size >= packSize + 3 && sfmps_IsZero((s8*)buf, packSize)) {
        *out_size = packSize;
        return;
    }

    skip = 0;
    while (size >= 4) {
        if (MPS_CheckDelim(buf) & 0x000d0000) {
            *out_size = skip;
            return;
        }
        skip++;
        buf++;
        size--;
    }
    if (0 < size && 4 > size && sfmps_IsBufEnd(self, buf, size)) {
        skip += size;
        size = 0;
    }
    if (0 < size && 4 > size && SFSET_GetCond(self, 0x55) != 0) {
        skip += size;
    }
    *out_size = skip;
}

static void sfmps_SetOutTerm(SfdHandle* self) {
    SFTRN_SetTermFlg(self, 1, 1);
    if (self->trn[1].vidIdx != 8)
        SFBUF_SetTermFlg(self, self->trn[1].vidIdx, 1);
    if (self->trn[1].termIdx != 8)
        SFBUF_SetTermFlg(self, self->trn[1].termIdx, 1);
    if (self->trn[1].usrIdx != 8)
        SFBUF_SetTermFlg(self, self->trn[1].usrIdx, 1);
}

/* Passes the end of the input on to the output buffers */
static s32 sfmps_ChkTerm(SfdHandle* self) {
    if (SFBUF_GetTermFlg(self, self->trn[1].bufIdx) == 1) {
        sfmps_SetOutTerm(self);
        return 1;
    }
    return 0;
}

/* Copies as much of the packet as fits into one chunk of sj */
static void sfmps_CopyChunk(SJ sj, u8* buf, s32 size, SJCK* ck) {
    sj->vtbl->GetChunk(sj, SJ_FREE, size, ck);
    MEM_Copy(ck->data, buf, ck->len);
    sj->vtbl->PutChunk(sj, SJ_DATA, ck);
}

/* Copies a packet to sj. Returns 0 while there is no room for it. */
static s32 sfmps_CopySj(SJ sj, u8* buf, s32 size) {
    SJCK ck;
    SJCK ck2;

    if (sj->vtbl->GetNumData(sj, SJ_FREE) < size) {
        return 0;
    }
    sfmps_CopyChunk(sj, buf, size, &ck);
    if (ck.len == 0) {
        return 0;
    }
    buf += ck.len;
    size -= ck.len;
    if (size > 0) {
        sfmps_CopyChunk(sj, buf, size, &ck2);
        if (ck2.len != size) {
            sfd_mps_underrun_count++;
        }
    }
    return 1;
}

/* Copies a packet to the joint the application registered for its stream. */
static s32 sfmps_CopyElementSj(SfdMps* mps, SJ sj, s32 stmId, u8* buf, s32 size) {
    void* arg = mps->notifyArg;
    void (*notify)(void* arg, s32 stmId) = mps->notify;
    s32 ret = sfmps_CopySj(sj, buf, size);

    if (ret == 1 && notify != NULL) {
        notify(arg, stmId);
    }
    return ret;
}

int sfmps_CopyPketData(SfdHandle* self, u8* buf, s32 size, s32* out_size, s32* out_flag) {
    int ret = 0;
    MPS_PKETHD hd;
    s32 work[12];
    SfdMps* mps;
    u32 stmId;
    u32 type;
    u32 sub;
    s64 pts;
    s32 pketSize;
    s32 idx;
    SJ sj;

    *out_size = 0;
    *out_flag = 0;
    mps = self->trn[1].hdr;
    if (MPS_GetPketHd(mps->mps, &hd)) {
        ret = SFLIB_SetErr(self, 0xff000d06);
    }

    stmId = hd.stream_id;
    type = hd.type;
    sub = hd.sub;
    pts = hd.pts;
    pketSize = hd.payload;
    idx = stmId - 0xbc;
    if ((u32)idx > 0x43) {
        *out_flag = 1;
        return SFLIB_SetErr(self, 0xff000d0f);
    }
    if (type > 3) {
        *out_flag = 1;
        return 0;
    }
    if (pketSize < 0) {
        return SFLIB_SetErr(self, 0xff000d0e);
    }
    if (pketSize == 0) {
        *out_size = 0;
        *out_flag = 1;
        return 0;
    }
    if (size < pketSize) {
        /* the packet is not complete yet: the end of the stream cut it */
        sfmps_ChkTerm(self);
        return 0;
    }

    sj = mps->sjOut[idx];
    if (sj != NULL) {
        *out_flag = sfmps_CopyElementSj(mps, sj, stmId, buf, pketSize);
    } else {
        *out_flag = sfmps_CopyPketFn[type](self, sub, buf, pketSize, pts, work);
    }

    switch (*out_flag) {
    case 1:
        *out_size = pketSize;
        break;
    case 0:
        break;
    default:
        ret = *out_flag;
        break;
    }
    return ret;
}

/* Whether the packet starts the next round of streams: with condition 0x37 the
 * stream numbers start over, otherwise the first stream comes back */
static s32 sfmps_IsNextRound(SfdHandle* self, s32 stmId, s32* prv, s32* first) {
    if (SFSET_GetCond(self, 0x37) != 0) {
        return stmId < *prv;
    }
    return stmId == *first;
}

int sfmps_CopyAudio(SfdHandle* self, s32 stream_kind, u8* buf, s32 size, s64 pts) {
    SfdMps* mps;
    s32 cond;

    if (SFSET_GetCond(self, 6) == 0)
        return 1;

    mps = self->trn[1].hdr;
    if (mps->selAud == -1)
        mps->selAud = stream_kind;
    if (mps->firstAud == -1)
        mps->firstAud = stream_kind;

    cond = SFSET_GetCond(self, 0x1e);
    if (cond != -1 && sfmps_IsNextRound(self, stream_kind, &mps->prvAud, &mps->firstAud)) {
        mps->selAud = cond;
    }
    mps->prvAud = stream_kind;
    if (mps->selAud != stream_kind)
        return 1;

    if (pts >= 0) {
        mps->ptsMin = (pts < mps->ptsMin) ? pts : mps->ptsMin;
        mps->segPtsMin = (pts < mps->segPtsMin) ? pts : mps->segPtsMin;
    }
    return sfmps_CopyDstBuft(self, self->trn[1].vidIdx, buf, size, pts);
}

/* Video stream to play when the header has not named one */
static s32 sfmps_SelectVideo(SfdHandle* self, s32 stmId) {
    s32 num[2];

    switch ((s32)SFSET_GetCond(self, 0x3b)) {
    case 1:
        return stmId;
    case 2:
        sfmps_GetStmNum(self, &num[0], &num[1]);
        if (num[1] >= 2) {
            return 2;
        }
        return stmId;
    default:
        return stmId;
    }
}

/* Whether the packet starts with a sequence or GOP header */
static s32 sfmps_IsSeqGop(u8* buf, s32 size) {
    if (size < 4) {
        return 0;
    }
    if (buf[0] != 0) {
        return 0;
    }
    if (buf[1] != 0) {
        return 0;
    }
    if (buf[2] != 1) {
        return 0;
    }
    if (buf[3] == 0xb3) {
        return 1;
    }
    return buf[3] == 0xb8;
}

int sfmps_CopyVideo(SfdHandle* self, s32 stream_kind, u8* buf, s32 size, s64 pts) {
    SfdMps* mps;
    s32 cond;

    if (SFSET_GetCond(self, 5) == 0)
        return 1;

    mps = self->trn[1].hdr;
    if (mps->selVid == -1) {
        MPS_SYSHDR sys;

        mps->selVid = sfmps_SelectVideo(self, stream_kind);
        MPS_GetSysHd(mps->mps, &sys, 1);
        if (sys.w3 == -1) {
            SFSET_SetCond(self, 0x49, 1);
        }
    }
    if (mps->firstVid == -1)
        mps->firstVid = stream_kind;

    cond = SFSET_GetCond(self, 0x1d);
    if (cond != -1 && sfmps_IsNextRound(self, stream_kind, &mps->prvVid, &mps->firstVid) &&
        mps->selVid != cond && sfmps_IsSeqGop(buf, size)) {
        mps->selVid = cond;
    }
    mps->prvVid = stream_kind;
    if (mps->selVid != stream_kind)
        return 1;

    return sfmps_CopyDstBuft(self, self->trn[1].termIdx, buf, size, pts);
}


int sfmps_CopyPrvate(SfdHandle* self, s32 kind, u8* buf, s32 size) {
    s32 hdr_out;

    if (SFHDS_SetHdr(self, kind, buf, size, &hdr_out)) {
        if (hdr_out != 0) {
            sfmps_CopyUsrSj(self, 0, buf - 0x12, size + 0x12);
        }
        return 1;
    }

    return sfmps_CopyUsrSj(self, kind, buf, size);
}

int sfmps_CopyUsrSj(SfdHandle* self, s32 ch, u8* buf, s32 size) {
    SfdUoch uoch;
    SJ sj;
    void (*fn)(SfdHandle* self, s32 ch);
    void (*usrFn)(void* arg, s32 ch);
    void* usrArg;
    s32 ret;

    if (self->trn[1].usrIdx == 8)
        return 1;

    SFBUF_GetUoch(self, self->trn[1].usrIdx, ch, &uoch);
    sj = uoch.sj;
    fn = uoch.fn;
    usrFn = uoch.usrFn;
    usrArg = uoch.usrArg;
    if (sj == NULL)
        return 1;

    ret = sfmps_CopySj(sj, buf, size);
    if (ret == 1) {
        if (fn != NULL)
            fn(self, ch);
        if (usrFn != NULL)
            usrFn(usrArg, ch);
    }
    return ret;
}

int sfmps_CopyPadding(void) {
    return 1;
}

int sfmps_CopyDstBuft(SfdHandle* self, s32 bufIdx, u8* buf, s32 size, s64 pts) {
    SfdRingInf inf;
    u8* adr;
    s32 len;
    u8* adr2;
    s32 len2;
    s32 arg;
    s32 ret = SFBUF_RingGetWrite(self, bufIdx, &inf);

    if (ret != 0)
        return ret;
    adr = inf.ck[0].data;
    len = inf.ck[0].len;
    adr2 = inf.ck[1].data;
    len2 = inf.ck[1].len;
    arg = inf.field_0x10[1];
    if (size > len + len2)
        return 0;

    if (bufIdx == 1) {
        SfdPtsEntry ent;

        if (SFPLY_SetPtsInfo != NULL) {
            SfdPtsInf ptsInf;

            ptsInf.pts = pts;
            ptsInf.size = size;
            if (SFPLY_SetPtsInfo(&self->tim.ptsBlk1, &ptsInf) == -1)
                return 0;
        }
        if (pts >= 0) {
            s32 full;

            if (SFPTS_IsPtsQueFull(self, bufIdx))
                return 0;
            ent.pts = pts;
            ent.pos = adr;
            ent.size = size;
            ret = SFPTS_WritePtsQue(self, bufIdx, &ent, &full);
            if (ret != 0)
                return ret;
        }
    } else if (bufIdx == 2) {
        if (SFPLY_SetPtsInfo != NULL) {
            SfdPtsInf ptsInf;

            ptsInf.pts = pts;
            ptsInf.size = size;
            if (SFPLY_SetPtsInfo(&self->tim.ptsBlk0, &ptsInf) == -1)
                return 0;
        }
    }

    if (size <= len) {
        MEM_Copy(adr, buf, size);
    } else {
        MEM_Copy(adr, buf, len);
        MEM_Copy(adr2, buf + len, size - len);
    }
    ret = SFBUF_RingAddWrite(self, bufIdx, size, arg);
    if (ret != 0)
        return ret;
    return 1;
}
static s32 sfmps_IsEndcode(SfdHandle* sfd, s32 delim) {
    if (delim != 0x80000)
        return 0;
    if (SFCON_IsEndcodeSkip(sfd) != 0 || SFCON_IsSystemEndcodeSkip(sfd) != 0)
        return 0;
    return 1;
}


int sfmps_ChkSupply(SfdHandle* self, u8* buf, s32 size, s32 a5) {
    SfdMps* mps_sub;
    s32 stream_idx;
    int delim;

    mps_sub = self->trn[1].hdr;
    stream_idx = self->trn[1].bufIdx;

    if (size >= 4) {
        /* CheckDelim returns bit flags (0x10000 video / 0x40000 audio /
           0x80000 endcode), hence the large-immediate comparisons */
        delim = MPS_CheckDelim(buf);
        if (delim == 0x80000) {
            if (self->trn[1].field_0x20 < 0) {
                self->trn[1].field_0x20 = SFBUF_GetRTot(self, stream_idx) + 4;
            }
            mps_sub->endcodeFlg = 1;
        } else if (delim != 0) {
            mps_sub->endcodeFlg = 0;
        }
    } else {
        delim = 0;
    }

    if (sfmps_IsEndcode(self, delim)) {
        SFTRN_SetTermFlg(self, 1, 1);
        if (self->trn[1].vidIdx != 8)
            SFBUF_SetTermFlg(self, self->trn[1].vidIdx, 1);
        if (self->trn[1].termIdx != 8)
            SFBUF_SetTermFlg(self, self->trn[1].termIdx, 1);
        if (self->trn[1].usrIdx != 8)
            SFBUF_SetTermFlg(self, self->trn[1].usrIdx, 1);
        return 0;
    }

    if (a5 < 4) {
        if (sfmps_ChkTerm(self) != 0)
            return 0;
    }

    if (size < 0x40) {
        if (delim == 0x10000 || delim == 0x40000) {
            sfmps_ChkTerm(self);
            return 0;
        }
        return 1;
    }

    return 1;
}

void sfmps_GetStmNum(SfdHandle* self, s32* out_a, s32* out_b) {
    SfdMps* mps_sub;
    MPS_WORK* mps_work;
    s32 max_a = 0, max_b = 0;
    int i;
    MPS_SYSHDR sys;

    mps_sub = self->trn[1].hdr;
    mps_work = mps_sub->mps;

    for (i = 0; i < 3; i++) {
        MPS_GetSysHd(mps_work, &sys, i);
        max_a = (max_a > sys.w2) ? max_a : sys.w2;
        max_b = (max_b > sys.w3) ? max_b : sys.w3;
    }

    mps_sub->field_0x008 = max_a;
    mps_sub->field_0x004 = max_b;
    *out_a = max_a;
    *out_b = mps_sub->field_0x004;
}

void sfmps_SetMvInf(SfdHandle* self) {
    SfdMps* mps_sub;
    MPS_WORK* mps_work;
    MPS_PACKHD pack;
    MPS_SYSHDR sys;

    mps_sub = self->trn[1].hdr;
    mps_work = mps_sub->mps;

    MPS_GetPackHd(mps_work, &pack);
    if (pack.rate >= 1)
        self->picInf.field_0x18 = pack.rate;

    MPS_GetSysHd(mps_work, &sys, 1);
    if (sys.w4 != -1)
        self->picInf.field_0x1c = sys.w4;

    if (self->picInf.field_0x24 == -1)
        self->picInf.field_0x24 = mps_sub->field_0x008;
    if (self->picInf.field_0x28 == -1)
        self->picInf.field_0x28 = mps_sub->field_0x004;
}

void sfmps_SetMpsHd(SfdHandle* self) {
    SfdAvp* avplay;
    SfdMpsHd* mpsHd;
    s64 ptsMax;
    SfdMps* sub;

    avplay = self->see.avplay;
    if (avplay == NULL) {
        mpsHd = NULL;
    } else {
        if (((SfdMps*)self->trn[1].hdr)->endcodeCnt > 0) {
            mpsHd = NULL;
        } else {
            mpsHd = &avplay->mpsHd;
        }
    }
    if (mpsHd == NULL) return;

    sub = self->trn[1].hdr;
    ptsMax = sub->segPtsMin;
    if (ptsMax == 0x7fffffffffffffffLL)
        return;

    self->tim.audioPts = ptsMax - mpsHd->ptsMin;

    if (mpsHd->state != 0) return;

    mpsHd->picRate = self->picInf.field_0x18 * 50;
    mpsHd->timeUnit = self->picInf.field_0x1c;
    mpsHd->field_0x00c = sub->field_0x004;
    mpsHd->field_0x010 = sub->field_0x008;
    mpsHd->firstPts = self->tim.firstPts;
    mpsHd->ptsMin = sub->ptsMin;
    mpsHd->field_0x028 = sub->firstVid;
    mpsHd->field_0x02c = sub->firstAud;
}

void sfmps_SetMpsRaw(SfdHandle* self, MPS_WORK* mps_work, u8* buf, s32 size) {
    SfdAvp* avplay;
    SfdMpsHd* mpsHd;
    SfdMpsRaw* raw;
    u8* dst;
    MPS_SYSHDR sys;
    s32 copy_size;

    avplay = self->see.avplay;
    if (avplay == NULL) {
        mpsHd = NULL;
    } else {
        if (((SfdMps*)self->trn[1].hdr)->endcodeCnt > 0) {
            mpsHd = NULL;
        } else {
            mpsHd = &avplay->mpsHd;
        }
    }
    if (mpsHd == NULL) return;

    if (mpsHd->state != 0) return;

    raw = &mpsHd->raw;
    MPS_GetLastSysHd(mps_work, &sys);
    copy_size = (size >= 0xb0) ? 0xb0 : size;

    if (sys.w3 > 0) {
        raw->packSize = copy_size;
        dst = raw->pack;
    } else if (sys.w2 > 0) {
        raw->sysSize = copy_size;
        dst = raw->sys;
    } else {
        return;
    }
    MEM_Copy(dst, buf, copy_size);
}

s32 SFMPS_Create(SfdHandle* self) {
    SfdMps* mps_sub;
    MPS_WORK* mps;

    mps_sub = &self->mps;
    self->trn[1].hdr = mps_sub;

    sfmps_InitInf(mps_sub);

    mps = MPS_Create();
    if (mps == NULL) {
        return SFLIB_SetErr(NULL, 0xff000d08);
    }

    if (MPS_GetErrInf(mps, sfmps_ErrFn, self)) {
        MPS_Destroy(mps);
        return SFLIB_SetErr(NULL, 0xff000d09);
    }

    mps_sub->mps = mps;
    self->writeNotify = NULL;
    self->writeNotifyArg = NULL;
    self->writeTotal = 0;
    self->notifyAddr = NULL;

    return 0;
}

void sfmps_InitInf(SfdMps* inf) {
    s32 i;

    inf->mps = NULL;
    inf->field_0x004 = 0;
    inf->field_0x008 = 0;
    inf->ptsMin = 0x7fffffffffffffffLL;
    inf->segPtsMin = 0x7fffffffffffffffLL;
    inf->endcodeCnt = 0;
    inf->prvVid = 0x7fffffff;
    inf->prvAud = 0x7fffffff;
    inf->firstVid = -1;
    inf->firstAud = -1;
    inf->selVid = -1;
    inf->selAud = -1;
    inf->endcodeFlg = 0;
    for (i = 0; i < 68; i++) {
        inf->sjOut[i] = NULL;
    }
    inf->notify = NULL;
    inf->notifyArg = NULL;
    inf->pketPos = -1;
}

s32 sfmps_ErrFn(SfdHandle* h, u32 err_code) {
    return SFLIB_SetErr(h, err_code);
}

int SFMPS_Destroy(SfdHandle* self) {
    SfdMps* mps_sub = self->trn[1].hdr;
    MPS_WORK* mps = mps_sub->mps;

    if (MPS_Destroy(mps)) {
        return SFLIB_SetErr(self, 0xff000d0a);
    }
    return 0;
}

int SFMPS_RequestStop(void) { return 0; }
int SFMPS_Start(void) { return 0; }
int SFMPS_Stop(void) { return 0; }
int SFMPS_Pause(void) { return 0; }

s32 SFMPS_GetWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000d0b);
}

s32 SFMPS_AddWrite(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000d0b);
}

s32 SFMPS_GetRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000d0b);
}

s32 SFMPS_AddRead(SfdHandle* h) {
    return SFLIB_SetErr(h, 0xff000d0b);
}

int SFMPS_Seek(SfdHandle* self) {
    SfdAvp* avplay = self->see.avplay;
    SfdMpsHd* mpsHd;
    SfdMpsRaw* raw;
    MPS_WORK* mps;
    SfdMps* mps_sub;
    int out1, out2;
    s32 ret1, ret2;
    s32 err;

    if (avplay == NULL) {
        mpsHd = NULL;
    } else if (((SfdMps*)self->trn[1].hdr)->endcodeCnt > 0) {
        mpsHd = NULL;
    } else {
        mpsHd = &avplay->mpsHd;
    }
    if (mpsHd == NULL)
        return 0;
    if (mpsHd->state == 0)
        return 0;

    mps_sub = self->trn[1].hdr;
    SFHDS_ReprocessHdr(self);
    mps = mps_sub->mps;

    raw = &mpsHd->raw;
    ret1 = MPS_DecHd(mps, raw->pack, raw->packSize, &out1, &out2);
    ret2 = MPS_DecHd(mps, raw->sys, raw->sysSize, &out1, &out2);

    if (ret1 != 0 || ret2 != 0) {
        err = SFLIB_SetErr(self, 0xff000d0d);
    } else {
        err = 0;
    }
    if (err != 0)
        return err;

    mps_sub->firstVid = mpsHd->field_0x028;
    mps_sub->firstAud = mpsHd->field_0x02c;
    self->tim.firstPts = mpsHd->firstPts;
    mps_sub->ptsMin = mpsHd->ptsMin;

    return 0;
}

u32 SFMPS_GetConcatCnt(SfdHandle* self) {
    SfdMps* ptr = self->trn[1].hdr;
    return ptr->endcodeCnt;
}

/* JP map: SFD_tr_sd_mps (MPEG system-stream demux transfer module interface) */
int SFMPS_RequestStop(void); int SFMPS_Start(void); int SFMPS_Stop(void); int SFMPS_Pause(void);
s32 SFMPS_GetWrite(SfdHandle* h); s32 SFMPS_AddWrite(SfdHandle* h); s32 SFMPS_GetRead(SfdHandle* h); s32 SFMPS_AddRead(SfdHandle* h);
const SfdTrIf SFD_tr_sd_mps = {
    SFMPS_Init, SFMPS_Finish, SFMPS_ExecServer, SFMPS_Create,
    SFMPS_Destroy, SFMPS_RequestStop, SFMPS_Start, SFMPS_Stop,
    SFMPS_Pause, SFMPS_GetWrite, SFMPS_AddWrite, SFMPS_GetRead,
    SFMPS_AddRead, SFMPS_Seek, NULL,
};

/* JP map: sfmps_CopyPketFn (per-packet-kind copy handlers) */
const SfmpsCopyPketFn sfmps_CopyPketFn[4] = {
    sfmps_CopyAudio, sfmps_CopyVideo, sfmps_CopyPrvate, sfmps_CopyPadding,
};
