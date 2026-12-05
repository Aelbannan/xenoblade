#include <harness_catalog.h>

extern void ahxsbf_mult_flt_ex(float *a, float *b, float *out);

typedef void (*AHXSBF_SynthFunc)(s32 *dst, s32 arg, s32 *out);

extern void ahxsbf_mult_float_win0(s32*, s32, s32*);
extern void ahxsbf_mult_float_win1(s32*, s32, s32*);
extern void ahxsbf_mult_float_win2(s32*, s32, s32*);
extern void ahxsbf_mult_float_win3(s32*, s32, s32*);
extern void ahxsbf_mult_float_win4(s32*, s32, s32*);
extern void ahxsbf_mult_float_win5(s32*, s32, s32*);
extern void ahxsbf_mult_float_win6(s32*, s32, s32*);
extern void ahxsbf_mult_float_win7(s32*, s32, s32*);
extern void ahxsbf_mult_float_win8(s32*, s32, s32*);
extern void ahxsbf_mult_float_win9(s32*, s32, s32*);
extern void ahxsbf_mult_float_win10(s32*, s32, s32*);
extern void ahxsbf_mult_float_win11(s32*, s32, s32*);
extern void ahxsbf_mult_float_win12(s32*, s32, s32*);
extern void ahxsbf_mult_float_win13(s32*, s32, s32*);
extern void ahxsbf_mult_float_win14(s32*, s32, s32*);
extern void ahxsbf_mult_float_win15(s32*, s32, s32*);

AHXSBF_SynthFunc pfn_ahxsbf_mult_float_win[16] = {
    ahxsbf_mult_float_win0,
    ahxsbf_mult_float_win1,
    ahxsbf_mult_float_win2,
    ahxsbf_mult_float_win3,
    ahxsbf_mult_float_win4,
    ahxsbf_mult_float_win5,
    ahxsbf_mult_float_win6,
    ahxsbf_mult_float_win7,
    ahxsbf_mult_float_win8,
    ahxsbf_mult_float_win9,
    ahxsbf_mult_float_win10,
    ahxsbf_mult_float_win11,
    ahxsbf_mult_float_win12,
    ahxsbf_mult_float_win13,
    ahxsbf_mult_float_win14,
    ahxsbf_mult_float_win15,
};


typedef struct {
    u8 pad_[0x14];
    s32 w[(0x1000 - 0x14) / sizeof(s32)];
} AHXSBF_SynthSlot;

void AHXSBF_Synthesize(s32 *base, s32 pcm, s32 idx, s32 *out) {
    s32 *hdr = base + idx;
    s32 cursor = hdr[1] - 0x40;
    hdr[1] = cursor & 0x3FF;
    s32 *buf = ((AHXSBF_SynthSlot *)base + idx)->w;
    s32 *dst = buf + (cursor & 0x3FF);
    s32 coeff = base[3];
    if ((pcm & 0x1F) != 0 || (coeff & 0x1F) != 0) {
        while (1) { }
    }
    ahxsbf_mult_flt_ex((float *)pcm, (float *)coeff, (float *)dst);
    AHXSBF_SynthFunc synth = pfn_ahxsbf_mult_float_win[hdr[1] >> 6];
    synth(buf + hdr[1], base[4], out);
}
