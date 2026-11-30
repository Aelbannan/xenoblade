// Auto-scaffolded catalog TU for CriWare/src/adx/ahx/ahx_sbf
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>

u32 ahxsbf_synthesis_filter_table2;
u32 ahxsbf_synthesis_window_table2;
u32 ahxsbf_init_cnt;
u32 ahxsbf_filter_flg;
u32 ahxsbf_ftbl; // name-guess: JP local labels 0x805E9AF8/0x805E9AFC (AHXDCD_SetupFtbl/Wtbl sources)
u32 ahxsbf_wtbl;
void AHXDCD_SetupFtbl(u32 val) { ahxsbf_ftbl = val; }

void AHXDCD_SetupWtbl(u32 val) { ahxsbf_wtbl = val; }

extern const float ahxsbf_scale_table[];

void ahxsbf_init_filter(void);

void AHXSBF_Init(void) {
    if (ahxsbf_init_cnt == 0) {
        ahxsbf_init_filter();
    }
    ahxsbf_init_cnt++;
}

/* SBF filter workspace (bss @ 0x805E64A8).
 * +0x00 dstF: aligned copy of the filter table (0x2000 bytes)
 * +0x04 dstW: aligned copy of the synthesis window table (0x800 bytes)
 * +0x0C flag: set once the tables have been prepared
 * +0x10 ftbl: source filter table (set via AHXDCD_SetupFtbl)
 * +0x14 wtbl: source window table (set via AHXDCD_SetupWtbl)
 */
typedef struct AhxSbfWork {
    void* dstF;
    void* dstW;
    u32 unk08;
    u32 flag;
    void* ftbl;
    void* wtbl;
} AhxSbfWork;

void ahxsbf_init_filter(void) {
    AhxSbfWork* w = (AhxSbfWork*)&ahxsbf_synthesis_filter_table2;
    u8* dst;
    u8* adst;
    u8* src;
    s32 i;
    s32 j;

    if (w->flag != 0) {
        return;
    }

    /* Copy the synthesis window table to a 32-byte aligned scratch buffer,
     * then normalize it in place (MWCC keeps the scale factor in f1). */
    src = (u8*)w->wtbl;
    w->dstW = (u8*)(((u32)src + 0x1F) & ~0x1F);
    dst = (u8*)w->dstW;
    for (i = 0x800; i >= 0; i--) {
        dst[i] = src[i];
    }

    /* Scale factor comes from MWCC's literal pool (ahxsbf_scale_table). */
    for (j = 0; j < 0x200; j++) {
        ((float*)w->dstW)[j] *= ahxsbf_scale_table[0];
    }

    /* Copy the filter table to its aligned scratch buffer. */
    src = (u8*)w->ftbl;
    w->dstF = (u8*)(((u32)src + 0x1F) & ~0x1F);
    adst = (u8*)w->dstF;
    for (j = 0x2000; j >= 0; j--) {
        adst[j] = src[j];
    }

    w->flag = 1;
}

void AHXSBF_Finish(void) {
    ahxsbf_init_cnt--;
}

AhxSbfWork* AHXSBF_Create(AhxSbfWork* self, u32 size) {
    memset(self, 0, size);
    self->unk08 = 64;
    self->dstW = (void*)64;
    self->ftbl = (void*)ahxsbf_synthesis_window_table2;
    self->flag = ahxsbf_synthesis_filter_table2;
    *(u8*)self = 1;
    return self;
}

void AHXSBF_Destroy(void* self) { memset(self, 0, 0x1014); }

/* SBF synthesis scale factor. */
const f32 ahxsbf_scale_table[2] = { 2147483648.0f, 0.0f };

