// AHX synthesis filter bank: 32 levels in, 32 samples out.
// libs/CriWare/src/adx/ahx/ahx_sbf2.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/ahx/ahx_sbf.h"

/* window routines, by the row of the ring buffer the newest samples are in */
void (*pfn_ahxsbf_mult_float_win[16])(f32* buf, f32* wtbl, s16* out) = {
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

void AHXSBF_Synthesize(AHXSBF* sbf, f32* pcm, s32 ch, s16* out) {
    f32* buf;
    f32* ftbl;

    sbf->pos[ch] = (sbf->pos[ch] - 64) & (AHXSBF_BUF_LEN - 1);
    buf = &sbf->buf[ch][sbf->pos[ch]];
    ftbl = sbf->ftbl;
    if (((u32)pcm & 31) != 0 || ((u32)ftbl & 31) != 0) {
        for (;;) {}
    }
    ahxsbf_mult_flt_ex(pcm, ftbl, buf);
    pfn_ahxsbf_mult_float_win[sbf->pos[ch] >> 6](&sbf->buf[ch][sbf->pos[ch]], sbf->wtbl, out);
}
