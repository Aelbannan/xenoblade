// CriWare Sofdec MPEG-2 picture-layer macroblock decoder (mpv_dec).
// Reconstructed from retail (Sony SDL-derived "mpv" decoder).
//
// All three slice decoders (I/P/B) share the same bit-buffer machine:
//   hi/lo = 64-bit bit accumulator, bc = bit count, ptr = word cursor.
// VLC tables are pointer variables in .bss filled at MPVVLC_Init time.

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.h"

extern int strcmp(const char* a, const char* b);

/* VLC table pointer variables (filled by mpv_vlc.c init code). */
extern s16* mpvvlc_motion_0;   /* motion code table */
extern s16* mpvvlc_motion_1;   /* motion code escape table */
extern s16* mpvvlc_mbai_i_0;   /* I-pic mb_addr_inc table */
extern s16* mpvvlc_mbai_i_1;   /* I-pic mb_addr_inc long-code table */
extern s16* mpvvlc_mbai_p_0;   /* P-pic mb_addr_inc table */
extern s16* mpvvlc_mbai_p_1;   /* P-pic mb_addr_inc long-code table */
extern s16* mpvvlc_mbai_b_0;   /* B-pic mb_addr_inc table */
extern s16* mpvvlc_mbai_b_1;   /* B-pic mb_addr_inc long-code table */
extern s16* mpvvlc_cbp;   /* coded_block_pattern table */
extern s16* mpvvlc_p_mbtype;   /* P-pic mb_type table */
extern s16* mpvvlc_b_mbtype;   /* B-pic mb_type table */


s32 mpvdec_MotionSub(MpvHn* self, MpvMvPair* mv, s32* out1, s32* out2);

s32 MPVDEC_CheckVersion(const char* version, unsigned int size, s32 v) {
    if (strcmp("2.067", version) != 0)
        return -1;
    if (size != 0xDAC)
        return -1;
    if (v != 0x80)
        return -1;
    return 0;
}

/* Refill the 64-bit bit accumulator from the chunk; extra = initial bit offset. */
static inline void mpvdec_Refill(MpvHn* self, s32 extra, u32* hi, u32* lo, s32* bc, u8** ptr) {
    u32 p = (u32)(uintptr_t)self->ck.data;
    u32 aligned = p & ~3u;
    *bc = (s32)((p - aligned) << 3);
    *hi = *(u32*)aligned;
    *lo = *(u32*)(aligned + 4);
    *hi <<= *bc;
    *ptr = (u8*)(aligned + 8);
    *bc += extra;
    if (*bc >= 0x20) {
        *bc -= 0x20;
        *hi = *lo << *bc;
        *lo = *(u32*)*ptr;
        *ptr += 4;
    } else {
        *hi <<= extra;
    }
}

static inline void mpvdec_SkipBits(u32* hi, u32* lo, s32* bc, u8** ptr, u32 len) {
    *bc += len;
    if (*bc >= 0x20) {
        *bc -= 0x20;
        *hi = *lo << *bc;
        *lo = *(u32*)*ptr;
        *ptr += 4;
    } else {
        *hi <<= len;
    }
}

/* Read 5 bits into c8c (dc_size chroma) when the ce8 bit-4 flag is set. */
static inline void mpvdec_ReadDcSizeC(MpvHn* self, u32* hi, u32* lo, s32* bc, u8** ptr) {
    u32 v5;
    if (*bc >= 0x1b) {
        *bc -= 0x1b;
        if (*bc != 0) {
            *hi |= *lo >> (5 - *bc);
            v5 = *hi >> 27;
            *hi = *lo << *bc;
        } else {
            v5 = *hi >> 27;
            *hi = *lo;
        }
        *lo = *(u32*)*ptr;
        *ptr += 4;
    } else {
        v5 = *hi >> 27;
        *hi <<= 5;
        *bc += 5;
    }
    self->quantScale = (s32)v5;
}

s32 MPVDEC_DecIpicMb(MpvHn* self, SJ sj) {
    SJCK rest_loop;  /* mid-slice split remainder */
    SJCK rest_end;   /* slice-end split remainder */
    s32 bc;
    u32 hi;
    u32 lo;
    u8* ptr;
    s32 new_cd8;
    s32 type;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);

    mpvdec_Refill(self, self->ckBit, &hi, &lo, &bc, &ptr);

    for (;;) {
        /* macroblock_address_increment VLC (9 bits); 0 ends the slice */
        u32 inc = hi >> 9;
        if (bc > 9)
            inc |= lo >> (0x29 - bc);
        if (inc == 0)
            break;

        s32 old_cd8 = self->mbIndex;
        for (;;) {
            /* macroblock_type VLC (12 bits) */
            u32 mb = hi >> 20;
            if (bc > 0x14)
                mb |= lo >> (0x34 - bc);

            s16 t;
            if ((mb >> 8) == 0)
                t = mpvvlc_mbai_i_0[mb];
            else
                t = mpvvlc_mbai_i_1[mb >> 6];

            u32 len = (u32)t & 0xF;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }

            type = (s32)(((u32)t >> 2) & 0xFF) >> 2;
            if (type == 0x22)
                continue;
            if (type == 0x23) {
                self->mbIndex += 0x21;
                continue;
            }
            if (type == 0x24) {
                type = -2;
                break;
            }
            {
                new_cd8 = self->mbIndex + type;
                self->mbIndex = new_cd8;
                self->mbType = (u32)t >> 10;
                if (new_cd8 > self->mbLast) {
                    type = -2;
                    break;
                }
                type = new_cd8 - old_cd8;
                self->mbX += type;
                while (self->mbX >= self->picAtr.mbWidth) {
                    self->mbX -= self->picAtr.mbWidth;
                    self->mbY++;
                }
            }
            break;
        }
        if ((u32)type == 0xFFFFFFFEu)
            break;

        if ((self->mbType & MPV_MB_QUANT) != 0)
            mpvdec_ReadDcSizeC(self, &hi, &lo, &bc, &ptr);

        self->bitsHi = hi;
        self->bitsLo = lo;
        self->bitCnt = bc;
        self->bitPtr = ptr;
        self->intraBlksFunc(self);
        self->intraFunc(self);
        if (self->stopRequest != 0)
            break;
        self->mbCbCnt--;
        if (self->mbCbCnt <= 0) {
            self->mbCbCnt = self->mbCbNum;
            self->mbCb(self->mbCtx);
        }
        bc = self->bitCnt;
        ptr = self->bitPtr;
        hi = self->bitsHi;
        lo = self->bitsLo;

        /* When few bytes remain in the chunk, split it and refill from the job. */
        s32 byte_off = bc & 7;
        s32 used = (bc - byte_off + 7) >> 3;
        s32 consumed = (s32)(ptr + used - 8) - (s32)(uintptr_t)self->ck.data;
        if (self->ck.len - consumed <= 0x800) {
            SJ_SplitChunk(&self->ck, consumed, &self->ck, &rest_loop);
            sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
            sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_loop);
            sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);
            mpvdec_Refill(self, byte_off, &hi, &lo, &bc, &ptr);
        }
    }

    /* Slice end: hand the remaining chunk back and advance to the next delim. */
    SJ_SplitChunk(&self->ck,
                  (s32)(ptr + ((bc + 7) >> 3) - 8) - (s32)(uintptr_t)self->ck.data,
                  &self->ck, &rest_end);
    sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
    sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_end);
    return MPV_GoNextDelimSj(sj);
}

s32 MPVDEC_DecPpicMb(MpvHn* self, SJ sj) {
    SJCK rest_loop;
    SJCK rest_end;
    s32 bc;
    u32 hi;
    u32 lo;
    u8* ptr;
    s32 mb_width;
    s32 first = 1;
    u32 len;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);

    mpvdec_Refill(self, self->ckBit, &hi, &lo, &bc, &ptr);

    for (;;) {
        s32 type;
        u32 inc = hi >> 9;
        if (bc > 9)
            inc |= lo >> (0x29 - bc);
        if (inc == 0)
            break;

        s32 old_cd8 = self->mbIndex;
        for (;;) {
            /* macroblock_type VLC (11 bits) */
            u32 mb = hi >> 21;
            if (bc > 0x15)
                mb |= lo >> (0x35 - bc);

            s16 t;
            if ((mb >> 7) == 0)
                t = mpvvlc_mbai_p_0[mb];
            else
                t = mpvvlc_mbai_p_1[mb >> 6];

            len = (u32)t & 0xF;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }

            type = (s32)(((u32)t >> 2) & 0xFF) >> 2;
            if (type == 0x22)
                continue;
            if (type == 0x23) {
                self->mbIndex += 0x21;
                continue;
            }
            if (type == 0x24) {
                type = -2;
                break;
            }
            {
                s32 new_cd8 = self->mbIndex + type;
                self->mbIndex = new_cd8;
                self->mbType = (u32)t >> 10;
                if (new_cd8 > self->mbLast) {
                    type = -2;
                    break;
                }
                type = new_cd8 - old_cd8;
                self->mbX += type;
                while ((mb_width = self->picAtr.mbWidth), self->mbX >= mb_width) {
                    self->mbX -= mb_width;
                    self->mbY++;
                }
            }
            break;
        }
        if ((u32)type == 0xFFFFFFFEu)
            break;

        /* First macroblock of a slice with a non-skipped type: reset predictors. */
        if (first == 0 && (u32)type > 1) {
            self->skipFunc(self, type);
            self->fwdMv.predX = 0; self->fwdMv.predY = 0; self->fwdMv.x = 0; self->fwdMv.y = 0;
            self->dcPred[1] = 0x400; self->dcPred[2] = 0x400; self->dcPred[0] = 0x400;
        }

        /* dc_size luma (5 bits) unless the flag is already set. */
        if ((self->mbType & MPV_MB_DECODED) == 0) {
            u32 code5 = hi >> 27;
            if (bc > 0x1b)
                code5 |= lo >> (0x3b - bc);
            /* entry: value << 8 | code length */
            s32 vlc = mpvvlc_p_mbtype[code5];
            len = vlc & 0xFF;
            vlc = (u32)vlc >> 8;
            self->mbType = vlc;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }
        }

        if ((self->mbType & MPV_MB_QUANT) != 0)
            mpvdec_ReadDcSizeC(self, &hi, &lo, &bc, &ptr);

        /* Forward motion vectors. */
        if ((self->mbType & MPV_MB_FORWARD) != 0) {
            s32 m;
            self->bitsHi = hi;
            self->bitsLo = lo;
            self->bitCnt = bc;
            self->bitPtr = ptr;
            m = mpvdec_MotionSub(self, &self->fwdMv, &self->fwdMv.x, &self->fwdMv.predX);
            m |= mpvdec_MotionSub(self, &self->fwdMv, &self->fwdMv.y, &self->fwdMv.predY);
            hi = self->bitsHi;
            lo = self->bitsLo;
            bc = self->bitCnt;
            ptr = self->bitPtr;
            if (m != 0)
                break;
        } else {
            self->fwdMv.predX = 0; self->fwdMv.predY = 0; self->fwdMv.x = 0; self->fwdMv.y = 0;
        }

        /* dct_type (9 bits). */
        if ((self->mbType & MPV_MB_PATTERN) != 0) {
            u32 code9 = hi >> 23;
            if (bc > 0x17)
                code9 |= lo >> (0x37 - bc);
            s32 vlc = mpvvlc_cbp[code9];
            len = vlc & 0xFF;
            vlc = ((u32)vlc >> 4) << 20;
            self->cbp = vlc;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }
        } else {
            self->cbp = 0;
        }

        self->bitsHi = hi;
        self->bitsLo = lo;
        self->bitCnt = bc;
        self->bitPtr = ptr;
        if ((self->mbType & MPV_MB_INTRA) != 0) {
            self->intraBlksFunc(self);
            self->intraFunc(self);
        } else {
            if (self->cbp != 0)
                self->nintraBlksFunc(self);
            self->mcFunc[MPV_MC_FORWARD](self);
            self->dcPred[1] = 0x400; self->dcPred[2] = 0x400; self->dcPred[0] = 0x400;
        }
        if (self->stopRequest != 0)
            break;
        self->mbCbCnt--;
        if (self->mbCbCnt <= 0) {
            self->mbCbCnt = self->mbCbNum;
            self->mbCb(self->mbCtx);
        }
        bc = self->bitCnt;
        ptr = self->bitPtr;
        hi = self->bitsHi;
        lo = self->bitsLo;

        s32 byte_off = bc & 7;
        s32 used = (bc - byte_off + 7) >> 3;
        s32 consumed = (s32)(ptr + used - 8) - (s32)(uintptr_t)self->ck.data;
        if (self->ck.len - consumed <= 0x800) {
            SJ_SplitChunk(&self->ck, consumed, &self->ck, &rest_loop);
            sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
            sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_loop);
            sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);
            mpvdec_Refill(self, byte_off, &hi, &lo, &bc, &ptr);
        }
        first = 0;
    }

    SJ_SplitChunk(&self->ck,
                  (s32)(ptr + ((bc + 7) >> 3) - 8) - (s32)(uintptr_t)self->ck.data,
                  &self->ck, &rest_end);
    sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
    sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_end);
    return MPV_GoNextDelimSj(sj);
}

void MPVDEC_ResetMv(MpvMvPair* mv) {
    mv->predX = 0;
    mv->predY = 0;
    mv->x = 0;
    mv->y = 0;
}

void MPVDEC_ResetDc(MpvHn* hn) {
    hn->dcPred[1] = 0x400;
    hn->dcPred[2] = 0x400;
    hn->dcPred[0] = 0x400;
}

s32 mpvdec_MotionSub(MpvHn* self, MpvMvPair* mv, s32* out1, s32* out2) {
    s32 bc = self->bitCnt;
    u32 hi = self->bitsHi;
    u32 lo = self->bitsLo;
    u8* ptr = self->bitPtr;
    /* 9-bit motion code. */
    u32 code = hi >> 21;
    s32 f_code = mv->rSize;
    s32 ret = 0;
    u32 mvscale = (u32)mv->rShift;
    s16 v16;
    s16* tbl;
    if (bc > 0x15)
        code |= lo >> (0x35 - bc);

    if ((code >> 7) == 0) {
        tbl = mpvvlc_motion_0;
        v16 = tbl[code];
    } else {
        tbl = mpvvlc_motion_1;
        v16 = tbl[code >> 6];
    }

    s32 v = (s8)v16;
    if (v == 0x7f) {
        ret = -1;
    } else {
        u32 len = (u16)v16 >> 8;
        bc += len;
        if (bc >= 0x20) {
            bc -= 0x20;
            hi = lo << bc;
            lo = *(u32*)ptr;
            ptr += 4;
        } else {
            hi <<= len;
        }
        if (v == 0) {
            *out1 = *out2;
        } else {
            if (f_code != 0) {
                /* Read f_code residual bits. */
                s32 residual;
                if (bc >= 0x20 - f_code) {
                    bc -= 0x20 - f_code;
                    if (bc != 0) {
                        hi |= lo >> (f_code - bc);
                        residual = (s32)(hi >> (0x20 - f_code));
                        hi = lo << bc;
                    } else {
                        residual = (s32)(hi >> (0x20 - f_code));
                        hi = lo;
                    }
                    lo = *(u32*)ptr;
                    ptr += 4;
                } else {
                    residual = (s32)(hi >> (0x20 - f_code));
                    bc += f_code;
                    hi <<= f_code;
                }
                {
                    /* sign-adjusted motion residual */
                    s32 t = mv->f - 1 - residual;
                    v <<= f_code;
                    v = (v > 0) ? (v - t) : (v + t);
                }
            }
            {
                v += *out2;
                s32 res = (s32)((u32)v << mvscale) >> mvscale;
                *out1 = res;
                *out2 = res;
            }
        }
        if (mv->fullPel != 0)
            *out1 <<= 1;
    }

    self->bitsHi = hi;
    self->bitsLo = lo;
    self->bitCnt = bc;
    self->bitPtr = ptr;
    return ret;
}

s32 MPVDEC_DecBpicMb(MpvHn* self, SJ sj) {
    SJCK rest_loop;
    SJCK rest_end;
    s32 bc;
    u32 hi;
    u32 lo;
    u8* ptr;
    s32 mb_width;
    s32 first = 1;
    u32 len;

    sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);

    mpvdec_Refill(self, self->ckBit, &hi, &lo, &bc, &ptr);

    for (;;) {
        s32 type;
        u32 inc = hi >> 9;
        if (bc > 9)
            inc |= lo >> (0x29 - bc);
        if (inc == 0)
            break;

        s32 old_cd8 = self->mbIndex;
        for (;;) {
            /* macroblock_type VLC (11 bits) */
            u32 mb = hi >> 21;
            if (bc > 0x15)
                mb |= lo >> (0x35 - bc);

            s16 t;
            if ((mb >> 7) == 0)
                t = mpvvlc_mbai_b_0[mb];
            else
                t = mpvvlc_mbai_b_1[mb >> 6];

            len = (u32)t & 0xF;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }

            type = (s32)(((u32)t >> 2) & 0xFF) >> 2;
            if (type == 0x22)
                continue;
            if (type == 0x23) {
                self->mbIndex += 0x21;
                continue;
            }
            if (type == 0x24) {
                type = -2;
                break;
            }
            {
                s32 new_cd8 = self->mbIndex + type;
                self->mbIndex = new_cd8;
                self->mbType = (u32)t >> 10;
                if (new_cd8 > self->mbLast) {
                    type = -2;
                    break;
                }
                type = new_cd8 - old_cd8;
                self->mbX += type;
                while ((mb_width = self->picAtr.mbWidth), self->mbX >= mb_width) {
                    self->mbX -= mb_width;
                    self->mbY++;
                }
            }
            break;
        }
        if ((u32)type == 0xFFFFFFFEu)
            break;

        if (first == 0 && (u32)type > 1) {
            self->skipFunc(self, type);
            self->dcPred[1] = 0x400; self->dcPred[2] = 0x400; self->dcPred[0] = 0x400;
        }

        /* dc_size (6 bits) unless the flag is already set. */
        if ((self->mbType & MPV_MB_DECODED) == 0) {
            u32 code6 = hi >> 26;
            if (bc > 0x1a)
                code6 |= lo >> (0x3a - bc);
            /* entry: value << 8 | code length */
            s32 vlc = mpvvlc_b_mbtype[code6];
            len = vlc & 0xFF;
            vlc = (u32)vlc >> 8;
            self->mbType = vlc;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }
        }

        if ((self->mbType & MPV_MB_QUANT) != 0)
            mpvdec_ReadDcSizeC(self, &hi, &lo, &bc, &ptr);

        /* Forward motion vectors. */
        if ((self->mbType & MPV_MB_FORWARD) != 0) {
            s32 m;
            self->bitsHi = hi;
            self->bitsLo = lo;
            self->bitCnt = bc;
            self->bitPtr = ptr;
            m = mpvdec_MotionSub(self, &self->fwdMv, &self->fwdMv.x, &self->fwdMv.predX);
            m |= mpvdec_MotionSub(self, &self->fwdMv, &self->fwdMv.y, &self->fwdMv.predY);
            hi = self->bitsHi;
            lo = self->bitsLo;
            bc = self->bitCnt;
            ptr = self->bitPtr;
            if (m != 0)
                break;
        }

        /* Backward motion vectors. */
        if ((self->mbType & MPV_MB_BACKWARD) != 0) {
            s32 m;
            self->bitsHi = hi;
            self->bitsLo = lo;
            self->bitCnt = bc;
            self->bitPtr = ptr;
            m = mpvdec_MotionSub(self, &self->backMv, &self->backMv.x, &self->backMv.predX);
            m |= mpvdec_MotionSub(self, &self->backMv, &self->backMv.y, &self->backMv.predY);
            hi = self->bitsHi;
            lo = self->bitsLo;
            bc = self->bitCnt;
            ptr = self->bitPtr;
            if (m != 0)
                break;
        }

        /* dct_type (9 bits). */
        if ((self->mbType & MPV_MB_PATTERN) != 0) {
            u32 code9 = hi >> 23;
            if (bc > 0x17)
                code9 |= lo >> (0x37 - bc);
            s32 vlc = mpvvlc_cbp[code9];
            len = vlc & 0xFF;
            vlc = ((u32)vlc >> 4) << 20;
            self->cbp = vlc;
            bc += len;
            if (bc >= 0x20) {
                bc -= 0x20;
                hi = lo << bc;
                lo = *(u32*)ptr;
                ptr += 4;
            } else {
                hi <<= len;
            }
        } else {
            self->cbp = 0;
        }

        self->bitsHi = hi;
        self->bitsLo = lo;
        self->bitCnt = bc;
        self->bitPtr = ptr;
        if ((self->mbType & MPV_MB_INTRA) != 0) {
            self->intraBlksFunc(self);
            self->intraFunc(self);
            self->fwdMv.predX = 0; self->fwdMv.predY = 0; self->fwdMv.x = 0; self->fwdMv.y = 0;
            self->backMv.predX = 0; self->backMv.predY = 0; self->backMv.x = 0; self->backMv.y = 0;
        } else {
            /* Pick the reconstruction callback by the ce8 low bits. */
            MpvMbFn fn = self->mcFunc[(self->mbType & (MPV_MB_FORWARD | MPV_MB_BACKWARD)) >> 2];
            self->mcFunc[MPV_MC_LAST] = fn;
            if (self->cbp != 0)
                self->nintraBlksFunc(self);
            fn(self);
            self->dcPred[1] = 0x400; self->dcPred[2] = 0x400; self->dcPred[0] = 0x400;
        }
        if (self->stopRequest != 0)
            break;
        self->mbCbCnt--;
        if (self->mbCbCnt <= 0) {
            self->mbCbCnt = self->mbCbNum;
            self->mbCb(self->mbCtx);
        }
        bc = self->bitCnt;
        ptr = self->bitPtr;
        hi = self->bitsHi;
        lo = self->bitsLo;

        s32 byte_off = bc & 7;
        s32 used = (bc - byte_off + 7) >> 3;
        s32 consumed = (s32)(ptr + used - 8) - (s32)(uintptr_t)self->ck.data;
        if (self->ck.len - consumed <= 0x800) {
            SJ_SplitChunk(&self->ck, consumed, &self->ck, &rest_loop);
            sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
            sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_loop);
            sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &self->ck);
            mpvdec_Refill(self, byte_off, &hi, &lo, &bc, &ptr);
        }
        first = 0;
    }

    SJ_SplitChunk(&self->ck,
                  (s32)(ptr + ((bc + 7) >> 3) - 8) - (s32)(uintptr_t)self->ck.data,
                  &self->ck, &rest_end);
    sj->vtbl->PutChunk(sj, SJ_FREE, &self->ck);
    sj->vtbl->UngetChunk(sj, SJ_DATA, &rest_end);
    return MPV_GoNextDelimSj(sj);
}
