// mps_dec.c - decoder of the MPEG system layer

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/mps/mps_types.h"


void MPSDEC_Init(void) {}
void MPSDEC_Finish(void) {}

void MPS_SetSystemFn(MPS_WORK* hn, mps_sys_fn fn, void* obj) {
    if (MPSLIB_CheckHn(hn) == 0) {
        hn->sys_fn = fn;
        hn->sys_obj = obj;
    }
}

void MPS_SetPsMapFn(MPS_WORK* hn, void* fn, void* obj) {
    if (MPSLIB_CheckHn(hn) == 0) {
        hn->psmap_fn = fn;
        hn->psmap_obj = obj;
    }
}

void MPS_SetPesFn(MPS_WORK *hn, mps_pes_fn fn, void *obj) {
    if (MPSLIB_CheckHn(hn) == 0) {
        hn->pes_fn = fn;
        hn->pes_obj = obj;
    }
}


void mpsdec_DecSysHd(MPS_WORK *hn, const u8 *src, u32 *size_out);
void mpsdec_DecPackHd(MPS_WORK *hn, const u8 *src, u32 *size_out);
void mpsdec_DecPketHd(MPS_WORK *hn, const u8 *src, u32 *size_out, s32 len_bytes);

s32 MPS_DecHd(MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *out_delim) {
    *used = 0;
    *out_delim = 0;
    if (MPSLIB_CheckHn(hn) != 0) return MPSLIB_SetErr(NULL, 0xFF020301);
    return hn->dec_fn(hn, buf, size, used, out_delim);
}

/* MPEG demux dispatch: checks the start-code delimiter and routes the stream
 * to the pack / system / packet header decoder, then notifies the PES handler. */
s32 mpsdec_DecOneHd(MPS_WORK *self, const u8 *buf, s32 size, s32 *used, s32 *out_delim);

s32 MPSDEC_DecHdMpeg1(MPS_WORK *hn, u8 *buf, s32 size, s32 *out_size, s32 *out_delim) {
    while (size >= 4) {
        s32 flg;
        s32 used;
        s32 ret = mpsdec_DecOneHd(hn, buf, size, &used, &flg);
        *out_delim |= flg;
        buf += used;
        size -= used;
        *out_size += used;
        if (ret == 0)
            break;
    }
    if ((*out_delim & 0x00020000) != 0) {
        u32 idx;
        if (hn->sys.audio_bound != 0) {
            idx = 0;
        } else {
            idx = 2;
            if (hn->sys.video_bound != 0)
                idx = 1;
        }
        /* save the current system header into the per-stream slot */
        hn->sys_save[idx] = hn->sys;
    }
    return 0;
}

/*
 * MPS bit reader: `cur` holds the unread bits at the top of the register
 * (bit 31 is the next bit), `next` is the following word, `bitpos` is the
 * number of bits consumed from the current 64-bit window (0..31) and `p`
 * points just past the words consumed so far.  `MPS_GETBITS` reads and
 * consumes `n` bits; `MPS_SKIPBITS` only consumes.
 */
#define MPS_GETBITS(n, out)                                                     \
    do {                                                                        \
        if (bitpos >= 32 - (n)) {                                               \
            bitpos -= 32 - (n);                                                 \
            if (bitpos) {                                                       \
                cur |= next >> ((n) - bitpos);                                  \
                (out) = cur >> (32 - (n));                                      \
                cur = next << bitpos;                                           \
            } else {                                                            \
                (out) = cur >> (32 - (n));                                      \
                cur = next;                                                     \
            }                                                                   \
            next = *p++;                                                        \
        } else {                                                                \
            (out) = cur >> (32 - (n));                                          \
            cur <<= (n);                                                        \
            bitpos += (n);                                                      \
        }                                                                       \
    } while (0)

#define MPS_SKIPBITS(n)                                                         \
    do {                                                                        \
        bitpos += (n);                                                          \
        if (bitpos >= 32) {                                                     \
            bitpos -= 32;                                                       \
            cur = next << bitpos;                                               \
            next = *p++;                                                        \
        } else {                                                                \
            cur <<= (n);                                                        \
        }                                                                       \
    } while (0)


s32 mpsdec_DecOneHd(MPS_WORK *self, const u8 *buf, s32 size, s32 *used, s32 *out_delim) {
    s32 ret = 0;
    s32 delim;

    *used = 0;
    delim = MPS_CheckDelim(buf);
    *out_delim = delim;
    switch (delim) {
    case 0x00010000: /* 0xBA: pack header */
        mpsdec_DecPackHd(self, buf, (u32 *)used);
        ret = 1;
        break;
    case 0x00020000: /* 0xBB: system header */
        mpsdec_DecSysHd(self, buf, (u32 *)used);
        ret = 1;
        break;
    case 0x00040000: /* 0xBC+: packet header */
        mpsdec_DecPketHd(self, buf, (u32 *)used, self->len_bytes);
        if (self->pes_fn != NULL) {
            self->pes_fn(self->pes_obj, self->pket.stream_id, self->pket.pts);
        }
        break;
    }
    return ret;
}


void mpsdec_DecPackHd(MPS_WORK *hn, const u8 *src, u32 *size_out) {
    u32 addr = (u32)src + 4;
    u32 aligned = addr & ~3u;
    u32 *p = (u32 *)aligned;
    int bitpos;
    u32 cur;
    u32 next;
    u32 marker, rate, scr_hi, scr_mid, scr_lo;
    u64 scr;

    bitpos = (int)((addr - aligned) << 3);
    cur = p[0];
    next = p[1];
    p += 2;
    cur <<= bitpos;

    /* first field: 2 bits; bitpos is byte-aligned so a crossing read can
     * only ever borrow exactly one bit */
    if (bitpos >= 30) {
        bitpos -= 30;
        if (bitpos) {
            cur |= next >> 1;
            marker = cur >> 30;
            cur = next << 1;
        } else {
            marker = cur >> 30;
            cur = next;
        }
        next = *p++;
    } else {
        marker = cur >> 30;
        cur <<= 2;
        bitpos += 2;
    }
    MPS_SKIPBITS(2);
    MPS_GETBITS(3, scr_hi);
    MPS_SKIPBITS(1);
    MPS_GETBITS(15, scr_mid);
    MPS_SKIPBITS(1);
    MPS_GETBITS(15, scr_lo);
    MPS_SKIPBITS(1);
    MPS_SKIPBITS(1);
    MPS_GETBITS(22, rate);

    scr = ((u64)scr_hi << 30) | ((u64)scr_mid << 15) | (u64)scr_lo;
    hn->pack.mpeg1 = (marker == 0) ? 1 : 0;
    hn->pack.scr = scr;
    hn->pack.rate = rate;
    *size_out = 12;
}


void mpsdec_DecSysHd(MPS_WORK *hn, const u8 *src, u32 *size_out) {
    u32 addr = (u32)src + 4;
    int bitpos;
    u32 cur;
    u32 next;
    u32 *p;
    u32 ext;
    MPS_SYS_CB cb;
    u8 *pend;

    p = (u32 *)(addr & ~3u);
    bitpos = (int)((addr - (u32)p) << 3);
    cur = p[0] << bitpos;
    next = p[1];
    p += 2;

    /* MPEG-1 system header: 16-bit rate bound, then the audio/video bound
     * and lock-flag fields, then the per-stream descriptors. */
    MPS_GETBITS(16, hn->sys.hdr_len);
    MPS_SKIPBITS(1);
    MPS_GETBITS(22, hn->sys.rate_bound);
    MPS_SKIPBITS(1);
    MPS_GETBITS(6, hn->sys.audio_bound);
    hn->sys.fixed_flag = cur >> 31;
    if (bitpos == 31) {
        cur = next;
        next = *p++;
        bitpos = 0;
    } else {
        cur <<= 1;
        bitpos += 1;
    }
    hn->sys.csps_flag = cur >> 31;
    if (bitpos == 31) {
        cur = next;
        next = *p++;
        bitpos = 0;
    } else {
        cur <<= 1;
        bitpos += 1;
    }
    hn->sys.audio_lock = cur >> 31;
    if (bitpos == 31) {
        cur = next;
        next = *p++;
        bitpos = 0;
    } else {
        cur <<= 1;
        bitpos += 1;
    }
    hn->sys.video_lock = cur >> 31;
    if (bitpos == 31) {
        cur = next;
        next = *p++;
        bitpos = 0;
    } else {
        cur <<= 1;
        bitpos += 1;
    }
    MPS_SKIPBITS(1);
    MPS_GETBITS(5, hn->sys.video_bound);
    MPS_GETBITS(8, ext);

    /* Stream descriptors follow while the next bit is set. */
    cb.num_desc = 0;
    for (;;) {
        u32 s_id, s_flag, s_size;
        if ((cur >> 31) == 0)
            break;
        MPS_GETBITS(8, s_id);
        MPS_SKIPBITS(2);
        s_flag = cur >> 31;
        if (bitpos == 31) {
            cur = next;
            next = *p++;
            bitpos = 0;
        } else {
            cur <<= 1;
            bitpos += 1;
        }
        MPS_GETBITS(13, s_size);
        cb.descs[cb.num_desc].stream_id = (u8)s_id;
        cb.descs[cb.num_desc].buf_scale = (u8)s_flag;
        cb.descs[cb.num_desc].buf_size = (u16)s_size;
        cb.num_desc++;
    }

    /* The consumed byte position is the end of this header; it must be
     * followed by the next pack's packet start code. */
    pend = (u8 *)((u32)p + ((bitpos + 7) >> 3) - 8);
    *size_out = (u32)(pend - src);
    if (MPS_CheckDelim(pend) == 0 && MPS_CheckDelim(pend + 1) == 0x00040000) {
        (*size_out)++;
    }

    if (hn->sys_fn != NULL) {
        cb.rate = hn->sys.rate_bound;
        cb.audio_bound = (u8)hn->sys.audio_bound;
        cb.fixed_flag = (u8)hn->sys.fixed_flag;
        cb.csps_flag = (u8)hn->sys.csps_flag;
        cb.audio_lock = (u8)hn->sys.audio_lock;
        cb.video_lock = (u8)hn->sys.video_lock;
        cb.video_bound = (u8)hn->sys.video_bound;
        cb.rate_restriction = (u8)((ext >> 7) & 1);
        cb.reserved = (u8)(ext & 0x7F);
        hn->sys_fn(hn->sys_obj, &cb);
    }
}

void mpsdec_DecPketHd(MPS_WORK *hn, const u8 *src, u32 *size_out, s32 len_bytes) {
    u32 addr = (u32)src + 3;
    u32 aligned = addr & ~3u;
    int bitpos;
    u32 cur;
    u32 next;
    u32 *p = (u32 *)aligned;
    s32 stream_id;
    u32 type, sub, v, bit;
    u32 pts_lo2, pts_hi2, pts_mid2;
    u32 dts_hi, dts_lo, dts_mid;
    u32 pts_hi, pts_mid, pts_lo;
    u32 consumed;
    u32 end, sz;

    bitpos = (int)((addr - aligned) << 3);
    cur = p[0];
    next = p[1];
    p += 2;
    cur <<= bitpos;

    MPS_GETBITS(8, stream_id);
    hn->pket.stream_id = stream_id;

    if ((u32)(stream_id - 0xE0) <= 0xF) {
        type = 1;
        sub = stream_id - 0xE0;
    } else if ((u32)(stream_id - 0xC0) <= 0x1F) {
        type = 0;
        sub = stream_id - 0xC0;
    } else if (stream_id == 0xBD) {
        type = 2;
        sub = 1;
    } else if (stream_id == 0xBF) {
        type = 2;
        sub = 2;
    } else if (stream_id == 0xBE) {
        type = 3;
        sub = 0;
    } else {
        type = 4;
        sub = 0;
    }
    hn->pket.type = type;
    hn->pket.sub = sub;

    if (len_bytes == 2) {
        if (bitpos >= 16) {
            bitpos -= 16;
            if (bitpos) {
                cur |= next >> (16 - bitpos);
                hn->pket.length = cur >> 16;
                cur = next << bitpos;
            } else {
                hn->pket.length = cur >> 16;
                cur = next;
            }
            next = *p++;
        } else {
            hn->pket.length = cur >> 16;
            cur <<= 16;
            bitpos += 16;
        }
        consumed = 6;
    } else {
        if (bitpos) {
            cur |= next >> (32 - bitpos);
            hn->pket.length = cur;
            cur = next << bitpos;
        } else {
            hn->pket.length = cur;
            cur = next;
        }
        next = *p++;
        consumed = 8;
    }

    if ((u32)(stream_id - 0xBE) <= 1) {
        *size_out = consumed;
        hn->pket.payload = hn->pket.length;
        return;
    }

    /* skip stuffing bytes (0xFF) */
    for (;;) {
        v = cur >> 24;
        if (bitpos > 24) {
            v |= next >> (56 - bitpos);
        }
        if (v != 0xFF) {
            break;
        }
        MPS_SKIPBITS(8);
    }

    v = cur >> 30;
    if (bitpos > 30) {
        v |= next >> (62 - bitpos);
    }
    if (v == 1) {
        u32 buf_size;
        /* P-STD buffer size */
        MPS_SKIPBITS(2);
        bit = cur >> 31;
        if (bitpos == 31) {
            cur = next;
            next = *p++;
            bitpos = 0;
        } else {
            cur <<= 1;
            bitpos += 1;
        }
        MPS_GETBITS(13, buf_size);
        buf_size <<= 7;
        if (bit) {
            buf_size <<= 3;
        }
        hn->pket.std_buf_size = buf_size;
    }

    v = cur >> 28;
    if (bitpos > 28) {
        v |= next >> (60 - bitpos);
    }
    if (v == 2) {
        /* MPEG-2 style: PTS only */
        MPS_SKIPBITS(4);
        MPS_GETBITS(3, pts_hi);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, pts_mid);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, pts_lo);
        MPS_SKIPBITS(1);
        hn->pket.pts = ((u64)pts_hi << 30) | ((u64)pts_mid << 15) | (u64)pts_lo;
        hn->pket.dts = -1LL;
    } else if (v == 3) {
        /* MPEG-2 style: PTS + DTS */
        MPS_SKIPBITS(4);
        MPS_GETBITS(3, pts_hi2);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, pts_mid2);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, pts_lo2);
        MPS_SKIPBITS(1);
        hn->pket.pts = ((u64)pts_hi2 << 30) | ((u64)pts_mid2 << 15) | (u64)pts_lo2;
        MPS_SKIPBITS(4);
        MPS_GETBITS(3, dts_hi);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, dts_mid);
        MPS_SKIPBITS(1);
        MPS_GETBITS(15, dts_lo);
        MPS_SKIPBITS(1);
        hn->pket.dts = ((u64)dts_hi << 30) | ((u64)dts_mid << 15) | (u64)dts_lo;
    } else {
        MPS_SKIPBITS(8);
        hn->pket.pts = -1LL;
        hn->pket.dts = -1LL;
    }

    end = (u32)p + ((bitpos + 7) >> 3) - 8;
    sz = end - (u32)src;
    *size_out = sz;
    hn->pket.payload = hn->pket.length + consumed - sz;
}

