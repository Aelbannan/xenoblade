// AHX decoder: MPEG audio layer 2 style frames of 1152 samples, decoded 96 samples at a time.
// libs/CriWare/src/adx/ahx/ahx_dcd.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_bsc.h"
#include "libs/CriWare/src/adx/ahx/ahx_dcd.h"

s32 AHXBSR_GetBitStm(void* bsr, s32 bits);
s32 AHXBSR_SearchSync(void* bsr);
s32 AHXBSR_IsDataAvailable(void* bsr, s32 bits);
void AHXSBF_Init(void);
void AHXSBF_Finish(void);
void* AHXSBF_Create(void* work, s32 size);
void AHXSBF_Destroy(void* sbf);
void AHXSBF_Synthesize(void* sbf, f32* pcm, s32 ch, s16* out);

#define AHXDCD_SBF_SIZE 0x101C
#define AHXDCD_ALIGN(p, n) (((u32)(p) + (n) - 1) & ~((n) - 1))

s32 ahxdcd_sfreq_tbl[2][4] = {
    {22050, 24000, 16000, 0},
    {44100, 48000, 32000, 0},
};

/* joint stereo bound, by AHXDCD_BHDR.field_0x04 and modeExt */
s32 ahxdc_jsb_table[3][4] = {
    {4, 8, 12, 16},
    {4, 8, 12, 16},
    {0, 4, 8, 16},
};

static s32 skg_init_count = 0;
f32* ahxdcd_mtbl = NULL;
s32 ahxdcd_init_cnt = 0;
u8 ahxdcd_hdrbuf[0x200] = {0};

/* The same key generator as in adx_bsc.c, which has the first primes as
 * constants instead of reading them from the table. */
static s32 SKG_GenerateKey(const char* str, s32 len, s16* k0, s16* km, s16* ka) {
    s16 key0;
    s16 keym;
    s16 keya;
    s32 i;

    if (skg_init_count == 0) {
        skg_init_count++;
    }

    *k0 = 0;
    *km = 0;
    *ka = 0;
    if (str == NULL && len <= 0) return 0;

    key0 = skg_prim_tbl[0x100];
    for (i = 0; i < len; i++) {
        key0 = skg_prim_tbl[(key0 * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    keym = skg_prim_tbl[0x200];
    for (i = 0; i < len; i++) {
        keym = skg_prim_tbl[(keym * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    keya = skg_prim_tbl[0x300];
    for (i = 0; i < len; i++) {
        keya = skg_prim_tbl[(keya * skg_prim_tbl[0x80 + str[i]]) % SKG_TBL_SIZE];
    }
    *k0 = key0;
    *km = keym;
    *ka = keya;
    return 0;
}

void AHXSJD_SetupAtbl(ATblEntry* tbl, s32 size) { AHXDCD_SetupAtbl(tbl, size); }

void AHXSJD_SetupMtbl(f32* tbl, s32 size) { ahxdcd_mtbl = tbl; }

void AHXSJD_SetupFtbl(f32* tbl, s32 size) { AHXDCD_SetupFtbl(tbl, size); }

void AHXSJD_SetupWtbl(f32* tbl, s32 size) { AHXDCD_SetupWtbl(tbl, size); }

void AHXDCD_Init(void) {
    if (ahxdcd_init_cnt == 0) {
        AHXSBF_Init();
    }
    ahxdcd_init_cnt++;
}

void AHXDCD_Finish(void) {
    if (--ahxdcd_init_cnt != 0) return;
    AHXSBF_Finish();
}

AHXDCD* AHXDCD_Create(void* work, s32 size) {
    AHXDCD* dcd = work;
    u32 area = AHXDCD_ALIGN(work, 8);
    void* sbf;

    memset((void*)area, 0, sizeof(AHXDCD));
    sbf = (void*)AHXDCD_ALIGN(area + sizeof(AHXDCD), 8);
    if ((u32)sbf + AHXDCD_SBF_SIZE < size) return NULL;
    dcd->sbf = AHXSBF_Create(sbf, AHXDCD_SBF_SIZE);
    if (dcd->sbf == NULL) return NULL;

    dcd->pcm = (f32 (*)[3][AHXDCD_NUM_LEV])AHXDCD_ALIGN(dcd->field_0x004, 32);
    memset(&dcd->inf, 0, 8);
    dcd->mtbl = ahxdcd_mtbl;
    dcd->outBps = 16;
    dcd->field_0x348 = 1;
    return dcd;
}

void AHXDCD_Destroy(AHXDCD* dcd) {
    void* sbf = dcd->sbf;

    if (sbf != NULL) {
        dcd->sbf = NULL;
        AHXSBF_Destroy(sbf);
    }
    memset(dcd, 0, sizeof(AHXDCD));
}

void AHXDCD_Reset(AHXDCD* dcd) {
    void* work = dcd->sbf;
    void* sbf;

    memset(&dcd->bhdr, 0, sizeof(dcd->bhdr));
    memset(&dcd->inf, 0, sizeof(dcd->inf));
    memset(dcd->bitalloc, 0, sizeof(dcd->bitalloc));
    memset(dcd->scfsi, 0, sizeof(dcd->scfsi));
    memset(dcd->scale, 0, sizeof(dcd->scale));
    memset(dcd->pcm, 0, 0x300);
    memset(dcd->field_0x8c4, 0, sizeof(dcd->field_0x8c4));
    sbf = dcd->sbf;
    dcd->hdrDecoded = 0;
    dcd->part = 0;

    if (sbf != NULL) {
        dcd->sbf = NULL;
        AHXSBF_Destroy(sbf);
        dcd->sbf = AHXSBF_Create(work, AHXDCD_SBF_SIZE);
    }
}

void AHXDCD_SetBsr(AHXDCD* dcd, void* bsr) {
    AHXDCD_Reset(dcd);
    dcd->bsr = bsr;
}

/* Reads the ADX header in front of the frames. */
void AHXDCD_DecodeHeader(AHXDCD* dcd) {
    void* bsr = dcd->bsr;
    ADXHDR hdr;
    s32 hdrSize;
    u8* p;
    u8* end;

    if (bsr == NULL) return;

    memset(&hdr, 0, sizeof(hdr));
    hdrSize = 0;
    p = ahxdcd_hdrbuf;
    end = p + 4;
    while (p != end) {
        *p++ = AHXBSR_GetBitStm(bsr, 8);
    }
    ADX_DecodeHeader(ahxdcd_hdrbuf, 4, &hdrSize, NULL);
    end += hdrSize;
    while (p != end) {
        *p++ = AHXBSR_GetBitStm(bsr, 8);
    }

    if (ADX_DecodeHeader(ahxdcd_hdrbuf, sizeof(ahxdcd_hdrbuf), &hdrSize, &hdr) >= 0) {
        dcd->inf.numCh = hdr.numChan;
        dcd->inf.sfreq = hdr.sfreq;
        dcd->inf.totalSmpl = hdr.totalSmpl;
        dcd->inf.plyPrm[0] = hdr.plyPrm[0];
        dcd->inf.plyPrm[1] = hdr.plyPrm[1];
        dcd->inf.hdrValid = 1;
        if (hdr.flags >= 0x10) {
            dcd->inf.key[0] = 0;
            if (skg_init_count == 0) {
                skg_init_count++;
            }
            SKG_GenerateKey("CRI-MW", 6, &dcd->inf.key[1], &dcd->inf.key[2], &dcd->inf.key[3]);
        } else if (hdr.flags >= 8) {
            memcpy(dcd->inf.key, dcd->extPrm, sizeof(dcd->inf.key));
        } else {
            memset(dcd->inf.key, 0, sizeof(dcd->inf.key));
        }
    }
}

s32 AHXDCD_DecodeBhdr(void* bsr, AHXDCD_BHDR* bhdr);
void AHXDCD_BhdrToDinf(AHXDCD_BHDR* bhdr, AHXDCD_INF* inf);
void AHXDCD_DecodeBitalloc2(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV]);
void AHXDCD_DecodeScale2(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV],
                         s32 (*scfsi)[AHXDCD_NUM_LEV], s32 (*scale)[3][AHXDCD_NUM_LEV]);
void AHXDCD_GetSample_Dequantize_Denormalize(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV],
                                             s32 (*scale)[3][AHXDCD_NUM_LEV], s32 part,
                                             f32 (*pcm)[3][AHXDCD_NUM_LEV], f32* mtbl);

/* Returns 0 when a frame header was decoded, 1 at the end of the stream and
 * -1 when more data is needed. */
s32 AHXDCD_DecodeFrmHdr(AHXDCD* dcd) {
    s32 sync;

    if (dcd->bsr == NULL) return -1;
    sync = AHXBSR_SearchSync(dcd->bsr);
    if (sync == -1) return -1;
    if (sync != 1) return 1;
    if (AHXBSR_IsDataAvailable(dcd->bsr, 20) == 0) return -1;
    if (AHXDCD_DecodeBhdr(dcd->bsr, &dcd->bhdr) < 0) return -1;

    AHXDCD_BhdrToDinf(&dcd->bhdr, &dcd->inf);
    AHXDCD_DecodeBitalloc2(dcd->bsr, &dcd->inf, dcd->bitalloc);
    AHXDCD_DecodeScale2(dcd->bsr, &dcd->inf, dcd->bitalloc, dcd->scfsi, dcd->scale);
    dcd->hdrDecoded = 1;
    dcd->part = 0;
    return 0;
}

s32 AHXDCD_IsEof(AHXDCD* dcd) { return dcd->part == 12; }

s32 AHXDCD_DecodeData(AHXDCD* dcd, s16* out, s32 ofst, s32 numSmpl) {
    s32 i;

    if (dcd->part == 12) return 0;
    AHXDCD_GetSample_Dequantize_Denormalize(dcd->bsr, &dcd->inf, dcd->bitalloc, dcd->scale,
                                            dcd->part >> 2, dcd->pcm, dcd->mtbl);
    for (i = 0; i < 3; i++) {
        AHXSBF_Synthesize(dcd->sbf, dcd->pcm[0][i], 0, out + i * AHXDCD_NUM_LEV);
    }
    dcd->part++;
    return 3 * AHXDCD_NUM_LEV;
}

s32 AHXDCD_GetOutBps(AHXDCD* dcd) { return dcd->outBps; }

s32 AHXDCD_GetOutSmpl(AHXDCD* dcd) { return 3 * AHXDCD_NUM_LEV; }

s32 AHXDCD_GetTotalNumSmpl(AHXDCD* dcd) {
    if (dcd->hdrDecoded == 0) return 0;
    return dcd->inf.totalSmpl;
}

void AHXDCD_SetExtPrm(AHXDCD* dcd, s16* key) { memcpy(dcd->extPrm, key, sizeof(dcd->extPrm)); }

s32 AHXDCD_DecodeBhdr(void* bsr, AHXDCD_BHDR* bhdr) {
    bhdr->field_0x00 = AHXBSR_GetBitStm(bsr, 1);
    bhdr->field_0x04 = 4 - AHXBSR_GetBitStm(bsr, 2);
    bhdr->field_0x08 = !AHXBSR_GetBitStm(bsr, 1);
    bhdr->field_0x0c = AHXBSR_GetBitStm(bsr, 4);
    bhdr->field_0x10 = AHXBSR_GetBitStm(bsr, 2);
    bhdr->field_0x14 = AHXBSR_GetBitStm(bsr, 1);
    bhdr->field_0x18 = AHXBSR_GetBitStm(bsr, 1);
    bhdr->mode = AHXBSR_GetBitStm(bsr, 2);
    bhdr->modeExt = AHXBSR_GetBitStm(bsr, 2);
    bhdr->field_0x24 = AHXBSR_GetBitStm(bsr, 1);
    bhdr->field_0x28 = AHXBSR_GetBitStm(bsr, 1);
    bhdr->field_0x2c = AHXBSR_GetBitStm(bsr, 2);
    if (bhdr->mode != 3 || bhdr->modeExt != 0) return -1;
    return 0;
}

void AHXDCD_BhdrToDinf(AHXDCD_BHDR* bhdr, AHXDCD_INF* inf) {
    if (inf->hdrValid == 0) {
        if (bhdr->mode == 3) {
            inf->numCh = 1;
        } else {
            inf->numCh = 2;
        }
    }
    if (bhdr->field_0x04 == 2) {
        inf->maxLev = AHXCMN_SetAlcInfTbl(0, &inf->atbl);
    } else {
        inf->maxLev = AHXDCD_NUM_LEV;
    }
    if (bhdr->mode == 1) {
        inf->bound = ahxdc_jsb_table[bhdr->field_0x04][bhdr->modeExt];
    } else {
        inf->bound = inf->maxLev;
    }
    if (inf->hdrValid == 0) {
        inf->sfreq = ahxdcd_sfreq_tbl[bhdr->field_0x00][bhdr->field_0x10];
    }
}

void AHXDCD_DecodeBitalloc2(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV]) {
    s32 i, c;
    s32 maxLev, numCh, bound;
    ATblEntry* atbl;

    atbl = inf->atbl;
    maxLev = inf->maxLev;
    numCh = inf->numCh;
    bound = inf->bound;

    /* below the joint-stereo bound every channel has its own allocation */
    for (i = 0; i < bound; i++) {
        for (c = 0; c < numCh; c++) {
            bitalloc[c][i] = AHXBSR_GetBitStm(bsr, atbl[i].entries[0].nbits);
        }
    }
    /* above it both channels share one */
    for (i = bound; i < maxLev; i++) {
        bitalloc[0][i] = bitalloc[1][i] = AHXBSR_GetBitStm(bsr, atbl[i].entries[0].nbits);
    }
    for (i = maxLev; i < AHXDCD_NUM_LEV; i++) {
        for (c = 0; c < numCh; c++) {
            bitalloc[c][i] = 0;
        }
    }
}

void AHXDCD_DecodeScale2(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV],
                         s32 (*scfsi)[AHXDCD_NUM_LEV], s32 (*scale)[3][AHXDCD_NUM_LEV]) {
    s32 maxLev = inf->maxLev;
    s32 numCh = inf->numCh;
    s32 i, c;

    /* level 0 carries a raw 2-bit code selecting the predictor seed */
    if (bitalloc[0][0] != 0) {
        scfsi[0][0] = AHXBSR_GetBitStm(bsr, 2);
    } else {
        scfsi[0][0] = 0;
    }

    /* levels above 0: XOR-differential decode driven by the 4-entry key */
    {
        s16 key = inf->key[scfsi[0][0]];
        for (i = 1; i < maxLev; i++) {
            if (bitalloc[0][i] != 0) {
                s32 t = AHXBSR_GetBitStm(bsr, 2);
                scfsi[0][i] = t ^ (key & 3);
            }
            key >>= 2;
        }
    }

    /* levels beyond the coded range carry no scale information */
    for (i = maxLev; i < AHXDCD_NUM_LEV; i++) {
        for (c = 0; c < numCh; c++) {
            scfsi[c][i] = 0;
        }
    }

    /* expand per-level scale factors for every channel */
    for (i = 0; i < maxLev; i++) {
        for (c = 0; c < numCh; c++) {
            if (bitalloc[c][i] != 0) {
                switch ((u32)scfsi[c][i]) {
                case 0:
                    scale[c][0][i] = AHXBSR_GetBitStm(bsr, 6);
                    scale[c][1][i] = AHXBSR_GetBitStm(bsr, 6);
                    scale[c][2][i] = AHXBSR_GetBitStm(bsr, 6);
                    break;
                case 1:
                    scale[c][0][i] = scale[c][1][i] = AHXBSR_GetBitStm(bsr, 6);
                    scale[c][2][i] = AHXBSR_GetBitStm(bsr, 6);
                    break;
                case 3:
                    scale[c][0][i] = AHXBSR_GetBitStm(bsr, 6);
                    scale[c][1][i] = scale[c][2][i] = AHXBSR_GetBitStm(bsr, 6);
                    break;
                case 2:
                    scale[c][0][i] = scale[c][1][i] = scale[c][2][i] = AHXBSR_GetBitStm(bsr, 6);
                    break;
                }
            } else {
                scale[c][0][i] = scale[c][1][i] = scale[c][2][i] = 63;
            }
        }
    }
    for (i = maxLev; i < AHXDCD_NUM_LEV; i++) {
        for (c = 0; c < numCh; c++) {
            scale[c][0][i] = scale[c][1][i] = scale[c][2][i] = 63;
        }
    }
}

void AHXDCD_GetSample_Dequantize_Denormalize(void* bsr, AHXDCD_INF* inf, s32 (*bitalloc)[AHXDCD_NUM_LEV],
                                             s32 (*scale)[3][AHXDCD_NUM_LEV], s32 part,
                                             f32 (*pcm)[3][AHXDCD_NUM_LEV], f32* mtbl) {
    static u32 mskptn[10] = {
        0x00, 0x01, 0x03, 0x07, 0x0F,
        0x1F, 0x3F, 0x7F, 0xFF, 0x00,
    };
    ATblEntry* atbl;
    s32 i, c;
    s32 nlev;
    s32 numCh, bound;
    s32 nbits;
    s32 maxLev;
    s32 k, v;
    f32 mul, add;

    numCh = inf->numCh;
    maxLev = inf->maxLev;
    bound = inf->bound;
    atbl = inf->atbl;

    for (i = 0; i < maxLev; i++) {
        for (c = 0; c < (i < bound ? numCh : 1); c++) {
            if (bitalloc[c][i] != 0) {
                ATblSubEntry* q = &atbl[i].entries[bitalloc[c][i]];
                f32 mult = mtbl[scale[c][part][i]];
                add = q->add * mult;
                mul = q->mul * mult;

                if (q->numCode == 3) {
                    nbits = q->nbits;
                    if (nbits <= 8) {
                        /* three codes fetched in one read */
                        s32 mask;
                        v = AHXBSR_GetBitStm(bsr, nbits * 3);
                        mask = mskptn[nbits];
                        pcm[c][2][i] = (f32)(v & mask) * mul + add;
                        v >>= nbits;
                        pcm[c][1][i] = (f32)(v & mask) * mul + add;
                        v >>= nbits;
                        pcm[c][0][i] = (f32)v * mul + add;
                    } else {
                        v = AHXBSR_GetBitStm(bsr, nbits);
                        pcm[c][0][i] = (f32)v * mul + add;
                        v = AHXBSR_GetBitStm(bsr, nbits);
                        pcm[c][1][i] = (f32)v * mul + add;
                        v = AHXBSR_GetBitStm(bsr, nbits);
                        pcm[c][2][i] = (f32)v * mul + add;
                    }
                } else {
                    /* one code groups three base-nlev digits */
                    nlev = q->nlev;
                    v = AHXBSR_GetBitStm(bsr, q->nbits);
                    if (nlev == 3) {
                        s32 d0 = v % 3;
                        s32 d1 = v / 3 % 3;
                        s32 d2 = v / 3 / 3 % 3;
                        pcm[c][0][i] = (f32)d0 * mul + add;
                        pcm[c][1][i] = (f32)d1 * mul + add;
                        pcm[c][2][i] = (f32)d2 * mul + add;
                    } else if (nlev == 5) {
                        s32 d0 = v % 5;
                        s32 d1 = v / 5 % 5;
                        s32 d2 = v / 5 / 5 % 5;
                        pcm[c][0][i] = (f32)d0 * mul + add;
                        pcm[c][1][i] = (f32)d1 * mul + add;
                        pcm[c][2][i] = (f32)d2 * mul + add;
                    } else if (nlev == 9) {
                        s32 d0 = v % 9;
                        s32 d1 = v / 9 % 9;
                        s32 d2 = v / 9 / 9 % 9;
                        pcm[c][0][i] = (f32)d0 * mul + add;
                        pcm[c][1][i] = (f32)d1 * mul + add;
                        pcm[c][2][i] = (f32)d2 * mul + add;
                    } else {
                        s32 d0 = v % nlev;
                        s32 d1 = v / nlev % nlev;
                        s32 d2 = v / nlev / nlev % nlev;
                        pcm[c][0][i] = (f32)d0 * mul + add;
                        pcm[c][1][i] = (f32)d1 * mul + add;
                        pcm[c][2][i] = (f32)d2 * mul + add;
                    }
                }
            } else {
                for (k = 0; k < 3; k++) {
                    pcm[c][k][i] = 0.0f;
                }
            }

            /* above the joint-stereo bound the second channel copies the first */
            if (numCh == 2 && i >= bound) {
                for (k = 0; k < 3; k++) {
                    pcm[1][k][i] = pcm[0][k][i];
                }
            }
        }
    }
    for (i = maxLev; i < AHXDCD_NUM_LEV; i++) {
        for (c = 0; c < numCh; c++) {
            for (k = 0; k < 3; k++) {
                pcm[c][k][i] = 0.0f;
            }
        }
    }
}
