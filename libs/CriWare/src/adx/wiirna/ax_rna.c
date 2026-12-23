#include <harness_catalog.h>
#include <string.h>
#include <revolution/AX.h>
#include <revolution/OS.h>
#include "libs/CriWare/src/adx/wiirna/ax_rna.h"

const char axrna_verstr[] = "\nAXRNA Ver.1.15 Build:Oct 28 2009 21:11:24\n";

// CRI build-banner pointer: AXRNA_Init touches it so the linker retains the version banner.
const char * const volatile axrna_build = axrna_verstr; // volatile-ok: CRI *_build banner pointer (see ahx_sjd.c)

/* Error messages of the unit, in the order of retail's string pool.  The
 * E80208xx/E80219xx/E80220xx/E80225xx entries that nothing uses here belong to
 * the Time Stretch functions (ADXWII_InitTS, ADXWII_AttachTS, ...) that the
 * linker dropped, so the pool cannot come from literals in the code. */
typedef struct {
    char e1070301[40];
    char e1070302[38];
    char e1070303[40];
    char e1070304[33];
    char e1070306[27];
    char e1070307[35];
    char e2071701[54];
    char e2071701_2[55];
    char e1070308[33];
    char e1070309[33];
    char e8020801[40];
    char e8020802[51];
    char e8020803[42];
    char e8022501[48];
    char e8020804[40];
    char e8020805[51];
    char e8020806[40];
    char e8020807[40];
    char e8020808[42];
    char e8020809[40];
    char e8020811[58];
    char e8022001[44];
    char e8022502[54];
    char e8021902[42];
    char e8021903[40];
    char e8022002[44];
    char e8021901[56];
    char e8021902_2[45];
    char e6112701[47];
    char e8043001[51];
    char e8043002[51];
} AXRNA_MES;

const AXRNA_MES axrna_mes = {
    "E1070301:Invalid parameter(maxnch<=0).\n",
    "E1070302:Invalid parameter(sj=null).\n",
    "E1070303:Invalid parameter(sj[]=null).\n",
    "E1070304:Not enough RNA handle.\n",
    "E1070306:Can't create SJ.\n",
    "E1070307:Can't acquire voice(AX).\n",
    "E2071701:DMA transfer(data) to A-RAM did not finish.\n",
    "E2071701:DMA transfer(flash) to A-RAM did not finish.\n",
    "E1070308:Invalid parameter(sw).\n",
    "E1070309:Invalid parameter(sw).\n",
    "E8020801:Invalid parameter(work=NULL).\n",
    "E8020802:Invalid parameter(size or max_unit_len).\n",
    "E8020803:ADXWII_InitTS() was not called.\n",
    "E8022501:Invalid parameter(60<=unit_len<=100).\n",
    "E8020804:Invalid parameter(work=NULL).\n",
    "E8020805:Invalid parameter(size or max_unit_len).\n",
    "E8020806:Invalid parameter(adxt=NULL).\n",
    "E8020807:Invalid parameter(adxt=NULL).\n",
    "E8020808:ADXWII_InitTS() was not called.\n",
    "E8020809:Invalid parameter(adxt=NULL).\n",
    "E8020811:Invalid parameter(unit_len<60 or unit_len>100).\n",
    "E8022001:ADXWII_AttachTS() was not called.\n",
    "E8022502:Invalid parameter(unit_len > max_unit_len).\n",
    "E8021902:ADXWII_InitTS() was not called.\n",
    "E8021903:Invalid parameter(adxt=NULL).\n",
    "E8022002:ADXWII_AttachTS() was not called.\n",
    "E8021901:Too many channels(Time Stretch is only mono).\n",
    "E8021902:TS output buffer is discontinuous.\n",
    "E6112701:Invalid sampling frequency(32028Hz).\n",
    "E8043001:Invalid parameter(wpadno<0 or wpadno>3).\n",
    "E8043002:Invalid parameter(wpadno<0 or wpadno>3).\n",
};

/* Sample rate converter of new handles */
u32 axrna_def_src_type = AX_SRC_TYPE_LINEAR;

/* MIX pan by pan + 15 */
u32 axrna_pan_tbl[0x1F] = {
    0x00000000, 0x00000004, 0x00000008, 0x0000000C, 0x00000010, 0x00000014, 0x00000018, 0x0000001C, 0x00000021, 0x00000025, 0x00000029, 0x0000002D, 0x00000031, 0x00000035, 0x00000039, 0x00000040, 0x00000044, 0x00000048, 0x0000004C, 0x00000051, 0x00000055, 0x00000059, 0x0000005D, 0x00000062, 0x00000066, 0x0000006A, 0x0000006E, 0x00000073, 0x00000077, 0x0000007B, 0x0000007F
};



// Decompiled CriWare ax_rna TU - high-level C reconstruction
// Matches retail assembly at 0x8039C384..0x8039DD7C



// External globals

/* One handle per open RNA decoder: the module work table is 16 of them.  The
 * per-channel state lives in parallel arrays indexed by the channel number,
 * which is why every server walk uses one pointer per array (stride 4 for the
 * object/voice/flag slots, 8 for the chunk pairs). */
#define AXRNA_MAX_HN   16
#define AXRNA_MAX_NCH  2
#define AXRNA_BUF_SMPL 0x1000 /* samples per channel in the playback ring */

struct AXRNA_OBJ {
    s8 enable;           /* 0x000 1 = handle in use */
    u8 sw;               /* 0x001 bit0 transfer running, bit1 playback running */
    s8 numChan;          /* 0x002 decoded channel count (1 = mono, 2 = stereo) */
    s8 chanNum;          /* 0x003 channel count the switches and room queries use */
    s32 playPos;         /* 0x004 playback position in samples, -1 = resync */
    AXVPB* voice[2];      /* 0x008 AX voice handle per channel */
    u8* buf[2];          /* 0x010 ring buffer base per channel */
    u32 bufSmpl;         /* 0x018 ring capacity in samples */
    s32 sfreq;           /* 0x01c sampling frequency */
    u8 _pad0x20[8];      /* 0x020 */
    SJ sjIn[2];       /* 0x028 memory journals handed in by the caller */
    SJ sjPlay[2];     /* 0x030 playback journals created here */
    SJCK chunkB[2];  /* 0x038 transfer source chunks */
    SJCK chunkA[2];  /* 0x048 transfer staging chunks */
    volatile s32 transBusy[2]; /* 0x058 1 = transfer of this channel in progress */
    s32 halfFeedPos;     /* 0x060 last fed block size in samples */
    s32 feedTotal;       /* 0x064 samples fed so far */
    volatile s32 flashBusy[2]; /* 0x068 1 = flash fill of this channel in progress */
    s32 flashPos;        /* 0x070 last filled block size in samples */
    s32 flashTotal;      /* 0x074 samples filled so far */
    u32 bitPerSmpl;      /* 0x078 bits per sample */
    s32 vol;             /* 0x07c output volume in 0.1 dB */
    s32 pan[2];          /* 0x080 pan per channel (-15..15) */
    s32 mixPanR;         /* 0x088 MIXInitChannel panR */
    s32 mixAuxA;         /* 0x08c MIXInitChannel auxA level */
    s32 mixAuxB;         /* 0x090 MIXInitChannel auxB level */
    s32 mixPan;          /* 0x094 MIXInitChannel pan */
    s32 mixFader;        /* 0x098 MIXInitChannel fader */
    u16 field_0x9c;      /* 0x09c */
    u16 field_0x9e;      /* 0x09e */
    u32 srcType;         /* 0x0a0 AX voice source type */
    s32 feedPos;         /* 0x0a4 samples the voice has already played */
    u32 feedCount;       /* 0x0a8 samples the server transferred */
    u8 _pad0xac[8];      /* 0x0ac */
    s32 streamMode;      /* 0x0b4 1 = Time Stretch feed (criware_80399F4C) */
    u8 _pad0xb8[4];      /* 0x0b8 */
    s32 tsSrcLen;        /* 0x0bc Time Stretch input length in samples */
    s32 tsRatio;         /* 0x0c0 Time Stretch output/input ratio in percent */
    s32 tsSkipCnt;       /* 0x0c4 consecutive skipped feeds */
    SJ sjTs[2];       /* 0x0c8 Time Stretch output journals */
    s32 fader[4];        /* 0x0d0 remote faders (AXRNA_SetMain) */
    u8 rmtSw;            /* 0x0e0 remote-control flags */
    u8 _pad0xe1[3];      /* 0x0e1 */
};                       /* 0x0e4 */

s32 axrna_init_cnt = 0;
u32 axrna_def_adjsfreq_fg = 0;
AXRNA_OBJ axrna_obj[AXRNA_MAX_HN] = {0};
u32 axrna_sfreq = 0;
s16* axrna_chunk_pool = NULL;

extern void RNAERR_CallErrFunc(const char* msg);
extern void RNAERR_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj);
extern void GCRNA_LockCs(void);
extern void GCRNA_UnlockCs(void);
extern void MIXInitChannel(AXVPB* vpb, u32 flags, s32 input, s32 auxA, s32 auxB, s32 pan,
                           s32 span, s32 auxC, s32 fader);
extern void MIXReleaseChannel(AXVPB* vpb);
extern void MIXSetInput(AXVPB* vpb, s32 input);
extern void MIXSetPan(AXVPB* vpb, s32 pan);
extern void MIXSetFader(AXVPB* vpb, s32 fader);
extern void MIXRmtSetFader(AXVPB* vpb, s32 chan, s32 fader);
extern void MIXRmtSetVolumes(AXVPB* vpb, u32 flags, s32 fader0, s32 fader1, s32 fader2,
                             s32 fader3, s32 aux0, s32 aux1, s32 aux2, s32 aux3);
extern void criware_8039B4E0(s16* src, s32 src_len, s16* dst, s32 dst_len);

void AXRNA_EntryErrFunc(void (*func)(void* obj, const char* msg), void* obj) { RNAERR_EntryErrFunc(func, obj); }

void axrna_voice_drop(void* voice);
void AXRNA_SetMain(AXRNA_OBJ* self, u32 index, s32 val);
void criware_8039A8E0(AXRNA_OBJ* self, u32 flags);
void axrna_update_play(AXRNA_OBJ* self);
void axrna_start_trans(AXRNA_OBJ* self);
void axrna_start_flash(AXRNA_OBJ* self);
void criware_80399F4C(AXRNA_OBJ* self);

static s32 AXRNA_GetPlaySw(AXRNA_OBJ* self) {
    if (self == NULL)
        return -1;
    return (self->sw >> 1) & 1;
}

static s32 AXRNA_GetTransSw(AXRNA_OBJ* self) {
    if (self == NULL)
        return -1;
    return self->sw & 1;
}

static void AXRNA_SetSrcType(AXRNA_OBJ* self, u32 type) {
    if (self != NULL) {
        self->srcType = type;
        self->field_0x9e = 1;
    }
}

static void AXRNA_SetAdjSfreqFlag(AXRNA_OBJ* self, u32 flag) {
    if (self != NULL) {
        self->field_0x9c = flag;
    }
}

void AXRNA_Init(void) {
    axrna_build;
    if (axrna_init_cnt == 0) {
        memset(axrna_obj, 0, sizeof(axrna_obj));
    }
    axrna_init_cnt++;
}

void AXRNA_Finish(void) {
    s32 i;
    if (--axrna_init_cnt == 0) {
        for (i = 0; i < AXRNA_MAX_HN; i++) {
            if (axrna_obj[i].enable == 1) {
                AXRNA_Destroy(&axrna_obj[i]);
            }
        }
        memset(axrna_obj, 0, sizeof(axrna_obj));
    }
}

/* AX callback: the voice was taken away from its handle. */
void axrna_voice_drop(void* voice) {
    s32 i, j;
    for (i = 0; i < AXRNA_MAX_HN; i++) {
        for (j = 0; j < AXRNA_MAX_NCH; j++) {
            if (voice == axrna_obj[i].voice[j]) {
                MIXReleaseChannel(axrna_obj[i].voice[j]);
                axrna_obj[i].voice[j] = NULL;
                return;
            }
        }
    }
}

AXRNA_OBJ* AXRNA_Create(SJ* sj, s32 maxnch, u8* work) {
    AXRNA_OBJ* rna;
    u32 i;
    s32 ch;

    if (maxnch <= 0) {
        RNAERR_CallErrFunc(axrna_mes.e1070301);
        return NULL;
    }
    if (sj == NULL) {
        RNAERR_CallErrFunc(axrna_mes.e1070302);
        return NULL;
    }
    for (i = 0; i < (u32)maxnch; i++) {
        if (sj[i] == NULL) {
            RNAERR_CallErrFunc(axrna_mes.e1070303);
            return NULL;
        }
    }
    for (i = 0; i < AXRNA_MAX_HN; i++) {
        if (axrna_obj[i].enable == 0)
            break;
    }
    if (i == AXRNA_MAX_HN) {
        RNAERR_CallErrFunc(axrna_mes.e1070304);
        return NULL;
    }
    rna = &axrna_obj[i];
    rna->chanNum = maxnch;
    rna->numChan = maxnch;
    for (i = 0; i < rna->numChan; i++) {
        rna->sjIn[i] = sj[i];
    }
    rna->vol = 0;
    rna->mixPanR = 0x7f;
    rna->mixAuxA = -960;
    rna->mixAuxB = -960;
    rna->mixPan = -960;
    rna->mixFader = 0;

    for (i = 0; i < rna->numChan; i++) {
        rna->buf[i] = work + i * (AXRNA_BUF_SMPL * 2);
        rna->bufSmpl = AXRNA_BUF_SMPL;
        rna->sjPlay[i] = SJRBF_Create(rna->buf[i], AXRNA_BUF_SMPL * 2, 0);
        if (rna->sjPlay[i] == NULL) {
            RNAERR_CallErrFunc(axrna_mes.e1070306);
            AXRNA_Destroy(rna);
            return NULL;
        }
        rna->voice[i] = AXAcquireVoice(AX_PRIORITY_MAX, axrna_voice_drop, 0);
        if (rna->voice[i] == NULL) {
            RNAERR_CallErrFunc(axrna_mes.e1070307);
            AXRNA_Destroy(rna);
            return NULL;
        }
        GCRNA_LockCs();
        if (rna->voice[i] != NULL) {
            MIXInitChannel(rna->voice[i], 3, rna->vol, rna->mixAuxA, rna->mixAuxB, rna->mixPan,
                           0x40, rna->mixPanR, rna->mixFader);
        }
        GCRNA_UnlockCs();
    }

    AXRNA_SetAdjSfreqFlag(rna, axrna_def_adjsfreq_fg);
    AXRNA_SetSrcType(rna, axrna_def_src_type);
    rna->field_0x9e = 0;
    AXRNA_SetSfreq(rna, 48000);
    AXRNA_SetBitPerSmpl(rna, 16);
    if (rna->numChan == 2) {
        AXRNA_SetOutPan(rna, 0, -15);
        AXRNA_SetOutPan(rna, 1, 15);
    } else {
        AXRNA_SetOutPan(rna, 0, 0);
    }
    rna->streamMode = 0;
    for (ch = 0; ch < 4; ch++) {
        AXRNA_SetMain(rna, ch, 0);
    }
    criware_8039A8E0(rna, 0x10);
    rna->sw = 0;
    rna->enable = 1;
    return rna;
}

void AXRNA_Destroy(AXRNA_OBJ* self) {
    s32 i;
    if (self == NULL)
        return;
    AXRNA_SetPlaySw(self, 0);
    AXRNA_SetTransSw(self, 0);
    for (i = 0; i < self->numChan; i++) {
        SJ sj = self->sjPlay[i];
        if (sj != NULL) {
            sj->vtbl->Destroy(sj);
        }
        GCRNA_LockCs();
        {
            void* v = self->voice[i];
            if (v != NULL) {
                MIXReleaseChannel(v);
                AXFreeVoice(self->voice[i]);
            }
        }
        GCRNA_UnlockCs();
    }
    memset(self, 0, 0xE4);
}

void AXRNA_SetTransSw(AXRNA_OBJ* self, s32 sw) {
    s32 i, cnt;

    if (self == NULL)
        return;
    if (sw == AXRNA_GetTransSw(self))
        return;
    if (sw == 1) {
        GCRNA_LockCs();
        for (i = 0; i < self->chanNum; i++) {
            self->sjPlay[i]->vtbl->Reset(self->sjPlay[i]);
            memset(&self->chunkB[i], 0, sizeof(self->chunkB[i]));
            memset(&self->chunkA[i], 0, sizeof(self->chunkA[i]));
            if (self->streamMode == 1) {
                self->sjTs[i]->vtbl->Reset(self->sjTs[i]);
            }
            self->transBusy[i] = 0;
        }
        self->halfFeedPos = 0;
        self->feedTotal = 0;
        self->flashPos = 0;
        self->flashTotal = 0;
        self->playPos = -1;
        self->feedPos = 0;
        self->tsSkipCnt = 0;
        self->sw |= 1;
        GCRNA_UnlockCs();
    } else if (sw == 0) {
        for (i = 0; i < self->chanNum; i++) {
            for (cnt = 0; cnt < 200; cnt++) {
                if (self->transBusy[i] == 0)
                    break;
            }
            if (cnt == 200) {
                RNAERR_CallErrFunc(axrna_mes.e2071701);
                return;
            }
            for (cnt = 0; cnt < 200; cnt++) {
                if (self->flashBusy[i] == 0)
                    break;
            }
            if (cnt == 200) {
                RNAERR_CallErrFunc(axrna_mes.e2071701_2);
                return;
            }
        }
        /* bug-for-bug: the mask keeps the playback bit only */
        self->sw &= 2;
    } else {
        RNAERR_CallErrFunc(axrna_mes.e1070308);
    }
}

void AXRNA_SetPlaySw(AXRNA_OBJ* self, s32 sw) {
    s32 i;
    s32 ofst;

    if (self == NULL)
        return;
    if (sw == AXRNA_GetPlaySw(self))
        return;
    GCRNA_LockCs();
    if (sw == 1) {
        /* start in the half of the ring the voice is not playing */
        if (self->feedPos == 0 || self->feedPos > AXRNA_BUF_SMPL / 2) {
            ofst = 0;
        } else {
            ofst = AXRNA_BUF_SMPL / 2;
        }
        for (i = 0; i < self->chanNum; i++) {
            if (self->voice[i] != NULL) {
                AXPBADDR addr;
                u32 loop = (u32)OSCachedToPhysical(self->buf[i]);
                u32 end = loop + self->bufSmpl * 2 - 2;
                u32 cur = loop + ofst;
                addr.loopFlag = 1;
                addr.format = AX_SAMPLE_FORMAT_PCM_S16;
                addr.loopAddressHi = (loop >> 1) >> 16;
                addr.loopAddressLo = (loop >> 1);
                addr.endAddressHi = (end >> 1) >> 16;
                addr.endAddressLo = (end >> 1);
                addr.currentAddressHi = (cur >> 1) >> 16;
                addr.currentAddressLo = (cur >> 1);
                AXSetVoiceAddr(self->voice[i], &addr);
                AXSetVoiceState(self->voice[i], AX_VOICE_RUN);
            }
        }
        self->sw |= 2;
    } else if (sw == 0) {
        for (i = 0; i < self->chanNum; i++) {
            if (self->voice[i] != NULL)
                AXSetVoiceState(self->voice[i], AX_VOICE_STOP);
        }
        /* bug-for-bug: the mask keeps the transfer bit only */
        self->sw &= 1;
    } else {
        RNAERR_CallErrFunc(axrna_mes.e1070309);
    }
    GCRNA_UnlockCs();
}

s32 AXRNA_GetNumData(AXRNA_OBJ* self) {
    SJ sj;

    if (self == NULL)
        return -1;
    sj = self->sjPlay[self->chanNum - 1];
    return 0x1000 - ((u32)sj->vtbl->GetNumData(sj, SJ_FREE) >> 1) - self->flashTotal;
}

s32 AXRNA_GetNumRoom(AXRNA_OBJ* rna) {
    SJ obj;
    if (rna == NULL) {
        return -1;
    }
    obj = rna->sjPlay[rna->chanNum - 1];
    return (unsigned int)obj->vtbl->GetNumData(obj, 0) >> 1;
}

void axrna_update_play(AXRNA_OBJ* self) {
    s32 i;
    s32 delta;
    s32 a4;
    AXVPB* voice;
    s32 cur;

    cur = self->playPos;
    voice = self->voice[self->chanNum - 1];
    if (voice == NULL)
        return;
    /* retail: (mem + 0x80000000) >> 1 -- addis/srwi pair */
    a4 = *(u32*)&voice->pb.addr.currentAddressHi
         - ((u32)OSCachedToPhysical(self->buf[self->chanNum - 1]) >> 1);
    self->feedPos = a4;
    if (a4 < 0 || a4 > (s32)self->bufSmpl) {
        for (;;) {
        }
    }
    if (cur == -1) {
        if (a4 == 0) {
            delta = 0;
        } else {
            cur = 0;
            self->playPos = 0;
        }
    }
    if (cur != -1) {
        /* wrap-around delta: 0x1000 - (cur - a4), or plain a4 - cur when ahead */
        delta = 0x1000 - (cur - a4);
        if (a4 > cur) {
            delta = a4 - cur;
        }
    }
    delta = (delta / 0x800) * 0x800;
    if (delta > 0) {
        SJCK out;
        s32 bytes = delta * 2;
        for (i = 0; i < self->chanNum; i++) {
            /* NB: keep the un-hoisted object load; hoisting it here shifts
             * register allocation on this function (baseline diff profile). */
            self->sjPlay[i]->vtbl->GetChunk(self->sjPlay[i], 1, bytes, &out);
            self->sjPlay[i]->vtbl->PutChunk(self->sjPlay[i], 0, &out);
        }
        {
            s32 v = self->playPos + delta;
            self->playPos = v;
            if (v >= 0x1000) {
                self->playPos = v - 0x1000;
            }
        }
    }
    self->feedCount += delta;
}

void axrna_start_trans(AXRNA_OBJ* self) {
    /* Walkers per retail: the per-channel slots are parallel arrays, so the
     * staging chunks (stride 8) and the channel slots (stride 4) advance
     * separately. */
    s32 i;
    SJ sj;
    SJ obj;
    SJCK chunkB;
    SJCK chunkD;
    SJCK chunkA;
    SJCK chunkC;
    s32 size;

    for (i = 0; i < self->chanNum; i++) {
        if (self->voice[i] == 0)
            goto next;
        if (self->transBusy[i] != 0)
            goto next;
        sj = self->sjPlay[i];
        sj->vtbl->GetChunk(sj, 0, 0x2000, &chunkA);
        obj = self->sjIn[i];
        obj->vtbl->GetChunk(obj, 1, chunkA.len, &chunkB);
        /* signed truncating divide-by-32 round-down (srawi/addze in retail) */
        size = ((chunkB.len < chunkA.len) ? chunkB.len : chunkA.len) / 0x20
               * 0x20;
        SJ_SplitChunk(&chunkA, size, &chunkA, &chunkC);
        sj = self->sjPlay[i];
        sj->vtbl->UngetChunk(sj, 0, &chunkC);
        SJ_SplitChunk(&chunkB, size, &chunkB, &chunkD);
        obj = self->sjIn[i];
        obj->vtbl->UngetChunk(obj, 1, &chunkD);
        if (size == 0)
            return;
        self->chunkB[i] = chunkB;
        self->chunkA[i] = chunkA;
        /* logical shift right here (srwi in retail), unlike start_flash */
        self->halfFeedPos = (u32)size >> 1;
        DCFlushRange(self->chunkB[i].data, (u32)self->chunkB[i].len);
        self->transBusy[i] = 1;
        memcpy(chunkA.data, chunkB.data, size);
        DCFlushRange(chunkA.data, size);
        if (self->transBusy[i] == 1) {
            obj = self->sjIn[i];
            obj->vtbl->PutChunk(obj, 0, &self->chunkB[i]);
            obj = self->sjPlay[i];
            obj->vtbl->PutChunk(obj, 1, &self->chunkA[i]);
            self->transBusy[i] = 0;
            if (i == self->chanNum - 1) {
                self->feedTotal += self->halfFeedPos;
            }
        }
    next:
        ;
    }
}

/* Time Stretch feed: resamples input-ring data into the output rings, then
 * mirrors one chunk per channel from the output rings back into the
 * playback rings. NB (bug-for-bug): the availability probe reads sjIn[0] but
 * every actual chunk op walks the per-channel pointer chp, and the skip
 * counter only resets on a successful feed. */
void criware_80399F4C(AXRNA_OBJ* self) {
    s32 dstx2;
    s32 srcx2;
    s32 i;
    s32 src_len;
    s32 dst_len;
    s32 m;
    SJCK chunk2;
    SJCK out;
    SJCK split1;
    SJCK chunk1;
    SJCK split2;

    src_len = self->tsSrcLen;
    dst_len = (src_len * self->tsRatio / 100) & ~3;
    if (self->chanNum > 1) {
        RNAERR_CallErrFunc(axrna_mes.e8021901);
        return;
    }

    dstx2 = dst_len * 2;
    srcx2 = src_len * 2;
    for (i = 0; i < self->chanNum; i++) {
        if ((u32)self->sjTs[i]->vtbl->GetNumData(self->sjTs[i], 0) >= (u32)dstx2) {
            if ((u32)self->sjIn[0]->vtbl->GetNumData(self->sjIn[0], 1) >= (u32)srcx2
                || self->tsSkipCnt > 2) {
                /* resample src_len input samples into a dst_len-sample chunk */
                self->sjTs[i]->vtbl->GetChunk(self->sjTs[i], 0, dstx2, &chunk1);
                if ((u32)chunk1.len < (u32)dstx2) {
                    RNAERR_CallErrFunc(axrna_mes.e8021902_2);
                    self->sjTs[i]->vtbl->UngetChunk(self->sjTs[i], 0, &chunk1);
                    return;
                }
                self->sjIn[i]->vtbl->GetChunk(self->sjIn[i], 1, srcx2, &chunk2);
                memcpy(axrna_chunk_pool, chunk2.data, chunk2.len);
                self->sjIn[i]->vtbl->PutChunk(self->sjIn[i], 0, &chunk2);
                m = (u32)chunk2.len >> 1;
                if (m < src_len) {
                    /* ring wrapped: pull the remainder, zero-fill any shortfall */
                    self->sjIn[i]->vtbl->GetChunk(self->sjIn[i], 1, (src_len - m) * 2,
                                                  &chunk2);
                    memcpy(&axrna_chunk_pool[m], chunk2.data, chunk2.len);
                    self->sjIn[i]->vtbl->PutChunk(self->sjIn[i], 0, &chunk2);
                    m += (u32)chunk2.len >> 1;
                    if (m < src_len) {
                        memset(&axrna_chunk_pool[m], 0, (src_len - m) * 2);
                    }
                }
                criware_8039B4E0(axrna_chunk_pool, src_len, (s16*)chunk1.data,
                                 dst_len);
                self->sjTs[i]->vtbl->PutChunk(self->sjTs[i], 1, &chunk1);
                self->tsSkipCnt = 0;
            } else {
                self->tsSkipCnt++;
            }
        }
        /* mirror one aligned chunk from the output ring to the playback ring */
        self->sjPlay[i]->vtbl->GetChunk(self->sjPlay[i], 0, 0x2000, &out);
        self->sjTs[i]->vtbl->GetChunk(self->sjTs[i], 1, out.len, &chunk1);
        /* signed round-to-multiple-of-32 of the smaller chunk size */
        {
            s32 n = out.len;
            if (chunk1.len < n) {
                n = chunk1.len;
            }
            m = n / 0x20 * 0x20;
        }
        SJ_SplitChunk(&out, m, &out, &split1);
        self->sjPlay[i]->vtbl->UngetChunk(self->sjPlay[i], 0, &split1);
        SJ_SplitChunk(&chunk1, m, &chunk1, &split2);
        self->sjTs[i]->vtbl->UngetChunk(self->sjTs[i], 1, &split2);
        memcpy(out.data, chunk1.data, m);
        DCFlushRange(out.data, m);
        self->sjTs[i]->vtbl->PutChunk(self->sjTs[i], 0, &chunk1);
        self->sjPlay[i]->vtbl->PutChunk(self->sjPlay[i], 1, &out);
        self->halfFeedPos = (u32)m >> 1;
        if (i == self->chanNum - 1) {
            self->feedTotal += (u32)m >> 1;
        }
        if (self->feedTotal > 0xBB80) {
            axrna_sfreq++;
        }
    }
}

void axrna_start_flash(AXRNA_OBJ* self) {
    s32 i;
    s32 size;
    SJCK out;
    SJCK split;

    for (i = 0; i < self->chanNum; i++) {
        if (self->flashBusy[i] != 0)
            goto next;
        {
            SJ sj = self->sjPlay[i];
            sj->vtbl->GetChunk(sj, 0, 0x2000, &out);
        }
        /* signed round-to-zero divide by 32 (srawi/addze in retail) */
        size = (out.len / 0x20) * 0x20;
        SJ_SplitChunk(&out, size, &out, &split);
        {
            SJ sj = self->sjPlay[i];
            sj->vtbl->UngetChunk(sj, 0, &split);
        }
        if (size == 0)
            return;
        self->chunkA[i] = out;
        self->flashPos = (s32)((u32)size >> 1);
        self->flashBusy[i] = 1;
        memset(out.data, 0, size);
        DCFlushRange(out.data, size);
        if (self->flashBusy[i] == 1) {
            SJ obj;
            obj = self->sjPlay[i];
            obj->vtbl->PutChunk(obj, 1, &self->chunkA[i]);
            self->flashBusy[i] = 0;
            if (i == self->chanNum - 1) {
                self->flashTotal += self->flashPos;
            }
        }
    next:
        ;
    }
}

void AXRNA_ExecServer(void) {
    u32 i;
    AXRNA_OBJ* rna;

    GCRNA_LockCs();
    for (i = 0; i < AXRNA_MAX_HN; i++) {
        rna = &axrna_obj[i];
        if (rna->enable != 1)
            continue;
        if (rna == NULL)
            continue;
        if (AXRNA_GetPlaySw(rna) == 1)
            axrna_update_play(rna);
        if (AXRNA_GetTransSw(rna) == 1) {
            if (rna->streamMode == 1)
                criware_80399F4C(rna);
            else
                axrna_start_trans(rna);
        } else if (AXRNA_GetPlaySw(rna) == 1 && rna->flashTotal < (s32)rna->bufSmpl) {
            axrna_start_flash(rna);
        }
    }
    GCRNA_UnlockCs();
}

void AXRNA_SetNumChan(AXRNA_OBJ* self, s32 numChan) {
    if (self != NULL) {
        self->chanNum = numChan;
    }
}

void AXRNA_SetSfreq(AXRNA_OBJ* self, s32 sfreq) {
    s32 ratioHi;
    u16 ratioLo;
    s32 i;
    AXPBSRC src;

    if (self == NULL)
        return;
    if (sfreq == 32028) {
        RNAERR_CallErrFunc(axrna_mes.e6112701);
    }
    self->sfreq = sfreq;
    /* 16.16 ratio to the rate of the AX mixer */
    ratioHi = sfreq / AX_SAMPLE_RATE;
    ratioLo = (sfreq << 8) / (AX_SAMPLE_RATE >> 8);
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL) {
            src.ratioHi = ratioHi;
            src.ratioLo = ratioLo;
            src.currentAddressFrac = 0;
            src.last_samples[0] = 0;
            src.last_samples[1] = 0;
            src.last_samples[2] = 0;
            src.last_samples[3] = 0;
            AXSetVoiceSrcType(self->voice[i], self->srcType);
            AXSetVoiceSrc(self->voice[i], &src);
        }
        GCRNA_UnlockCs();
    }
}

void AXRNA_SetOutVol(AXRNA_OBJ* self, s32 vol) {
    s32 t;
    s32 v;
    s32 i;
    if (self == NULL)
        return;
    t = vol & (vol >> 31);
    v = -960;
    if (t > -960)
        v = t;
    if (v == self->vol)
        return;
    self->vol = v;
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL)
            MIXSetInput(self->voice[i], v);
        GCRNA_UnlockCs();
    }
}

void AXRNA_SetOutPan(AXRNA_OBJ* self, s32 index, s32 pan) {
    if (self == NULL)
        return;
    if (index >= self->numChan)
        return;
    pan = (pan < 15) ? pan : 15;
    pan = (pan > -15) ? pan : -15;
    if (pan == self->pan[index])
        return;
    self->pan[index] = pan;
    GCRNA_LockCs();
    if (self->voice[index] != NULL)
        MIXSetPan(self->voice[index], axrna_pan_tbl[pan + 15]);
    GCRNA_UnlockCs();
}

void AXRNA_SetBitPerSmpl(AXRNA_OBJ* self, s32 val) {
    if (self != NULL) {
        self->bitPerSmpl = val;
    }
}

s32 AXRNA_SetStmHdInfo(AXRNA_OBJ* self, u8* info) { return 0; }

s32 AXRNA_DiscardData(AXRNA_OBJ* self, s32 nsmpl) { return 0; }

void AXRNA_SetMain(AXRNA_OBJ* self, u32 index, s32 val) {
    s32 i;

    if (self == NULL)
        return;
    if (index > 3) {
        RNAERR_CallErrFunc(axrna_mes.e8043001);
        return;
    }
    val = (val < 0) ? val : 0;
    val = (val > -960) ? val : -960;
    if (val == self->fader[index])
        return;
    self->fader[index] = val;
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL)
            MIXRmtSetFader(self->voice[i], index, self->fader[index]);
        GCRNA_UnlockCs();
    }
}

/* Selects the outputs of the handle: bits 0-3 the speakers of the remotes,
 * bit 4 the main mix. */
void criware_8039A8E0(AXRNA_OBJ* self, u32 flags) {
    s32 i;
    s32 fader0 = -960;
    s32 fader1 = -960;
    s32 fader2 = -960;
    s32 fader3 = -960;

    if (self == NULL)
        return;
    self->rmtSw = flags & 0x1f;
    for (i = 0; i < self->numChan; i++) {
        GCRNA_LockCs();
        if (self->voice[i] != NULL) {
            if (flags & 0x10) {
                MIXSetFader(self->voice[i], self->mixFader);
            } else {
                MIXSetFader(self->voice[i], -960);
            }
            if (flags & 1)
                fader0 = self->fader[0];
            if (flags & 2)
                fader1 = self->fader[1];
            if (flags & 4)
                fader2 = self->fader[2];
            if (flags & 8)
                fader3 = self->fader[3];
            if (flags & 0xf) {
                MIXRmtSetVolumes(self->voice[i], 0, fader0, fader1, fader2, fader3,
                                 -960, -960, -960, -960);
                AXSetVoiceRmtOn(self->voice[i], 1);
            } else {
                AXSetVoiceRmtOn(self->voice[i], 0);
            }
        }
        GCRNA_UnlockCs();
    }
}
