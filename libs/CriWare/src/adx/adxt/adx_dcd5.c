// ADX ADPCM block decoders for stream versions with encrypted scales.
// libs/CriWare/src/adx/adxt/adx_dcd5.c
#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"

/* Samples per block and channel, and the distance between the blocks of the
 * two channels (2 bytes of scale, 16 bytes of samples). */
#define ADX_BLK_SMPL 32
#define ADX_BLK_BYTE 18

/* A scale with this bit set ends the data. */
#define ADX_SCALE_END 0x8000

#define ADX_CLIP16(x)                      \
    if ((u32)((x) + 0x8000) > 0xFFFF) {    \
        if ((x) < -0x8000) (x) = -0x8000;  \
        else if ((x) > 0x7FFF) (x) = 0x7FFF; \
    }

/* 1 = mix stereo data down to both outputs */
extern s32 adxdcd_ste4_fallback_flag;

/* Value of a 4-bit sample */
const s32 adxdcd_nibble_table[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1,
};

/* Decodes nblk blocks of one channel.  dly holds the last two samples, key the
 * running scale key (key = key * km + ka).  Returns the number of blocks
 * decoded. */
s32 ADX_DecodeMono4(s8* data, s32 nblk, s16* out, s16* dly,
                    s16 c1, s16 c2, s16* key, s16 km, s16 ka) {
    s32 s1;
    s32 s2;
    s32 i;
    s32 j;
    s16 scale;
    s32 k;
    s8 smpl;

    s1 = dly[0];
    s2 = dly[1];
    for (i = 0; i < nblk; i++) {
        scale = *(s16*)data;
        if (scale & ADX_SCALE_END) return i;
        k = *key;
        scale = ((scale ^ k) & 0x1FFF) + 1;
        *key = (k * km + ka) & 0x7FFF;
        data += 2;
        for (j = 0; j < ADX_BLK_SMPL / 2; j++) {
            smpl = *data++;
            s2 = (c1 * s1 + c2 * s2) >> 12;
            s2 += (smpl >> 4) * scale;
            ADX_CLIP16(s2);
            out[0] = s2;
            s1 = (c1 * s2 + c2 * s1) >> 12;
            s1 += adxdcd_nibble_table[smpl & 0xF] * scale;
            ADX_CLIP16(s1);
            out[1] = s1;
            out += 2;
        }
    }
    dly[0] = s1;
    dly[1] = s2;
    return nblk;
}

/* Decodes stereo data and writes the mix of both channels to both outputs. */
s32 ADX_DecodeSte4AsMono(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                       s16 c1, s16 c2, s16* key, s16 km, s16 ka) {
    s32 lR;
    s32 mix;
    s32 r1;
    s32 l1;
    s32 l2;
    s32 r2;
    s32 i;
    s32 smplL;
    s32 smplR;
    s16 scaleL;
    s16 scaleR;
    s32 num;
    s32 j;
    s32 hL;
    s32 hR;
    s32 lL;
    s16 hdr;

    num = nblk / 2;
    l1 = dlyL[0];
    l2 = dlyL[1];
    r1 = dlyR[0];
    r2 = dlyR[1];
    for (i = 0; i < num; i++) {
        hdr = *(s16*)data;
        if (hdr & ADX_SCALE_END) return i * 2;
        scaleL = ((hdr ^ *key) & 0x1FFF) + 1;
        *key = (*key * km + ka) & 0x7FFF;
        hdr = *(s16*)(data + ADX_BLK_BYTE);
        if (hdr & ADX_SCALE_END) return i * 2;
        scaleR = ((hdr ^ *key) & 0x1FFF) + 1;
        *key = (*key * km + ka) & 0x7FFF;
        data += 2;
        for (j = 0; j < ADX_BLK_SMPL / 2; j++) {
            smplL = data[0];
            smplR = data[ADX_BLK_BYTE];
            data++;
            hL = smplL >> 4;
            l2 = ((c1 * l1 + c2 * l2) >> 12) + hL * scaleL;
            ADX_CLIP16(l2);
            hR = smplR >> 4;
            r2 = ((c1 * r1 + c2 * r2) >> 12) + hR * scaleR;
            ADX_CLIP16(r2);
            mix = (l2 + r2) * 7 / 10;
            ADX_CLIP16(mix);
            outR[0] = mix;
            outL[0] = mix;
            lL = adxdcd_nibble_table[smplL & 0xF];
            lR = adxdcd_nibble_table[smplR & 0xF];
            l1 = ((c1 * l2 + c2 * l1) >> 12) + lL * scaleL;
            ADX_CLIP16(l1);
            r1 = ((c1 * r2 + c2 * r1) >> 12) + lR * scaleR;
            ADX_CLIP16(r1);
            mix = (l1 + r1) * 7 / 10;
            ADX_CLIP16(mix);
            outR[1] = mix;
            outL[1] = mix;
            outL += 2;
            outR += 2;
        }
        data += ADX_BLK_BYTE;
    }
    dlyL[0] = l1;
    dlyL[1] = l2;
    dlyR[0] = r1;
    dlyR[1] = r2;
    return nblk;
}

/* Decodes stereo data: blocks of the left and the right channel alternate. */
s32 ADX_DecodeSte4AsSte(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                       s16 c1, s16 c2, s16* key, s16 km, s16 ka) {
    s32 r1;
    s32 l1;
    s32 l2;
    s32 r2;
    s32 i;
    s32 smplL;
    s32 smplR;
    s16 scaleL;
    s16 scaleR;
    s32 num;
    s32 j;
    s32 hL;
    s32 hR;
    s32 lL;
    s32 lR;
    s16 hdr;

    num = nblk / 2;
    l1 = dlyL[0];
    l2 = dlyL[1];
    r1 = dlyR[0];
    r2 = dlyR[1];
    for (i = 0; i < num; i++) {
        hdr = *(s16*)data;
        if (hdr & ADX_SCALE_END) return i * 2;
        scaleL = ((hdr ^ *key) & 0x1FFF) + 1;
        *key = (*key * km + ka) & 0x7FFF;
        hdr = *(s16*)(data + ADX_BLK_BYTE);
        if (hdr & ADX_SCALE_END) return i * 2;
        scaleR = ((hdr ^ *key) & 0x1FFF) + 1;
        *key = (*key * km + ka) & 0x7FFF;
        data += 2;
        for (j = 0; j < ADX_BLK_SMPL / 2; j++) {
            smplL = data[0];
            smplR = data[ADX_BLK_BYTE];
            data++;
            hL = smplL >> 4;
            l2 = ((c1 * l1 + c2 * l2) >> 12) + hL * scaleL;
            ADX_CLIP16(l2);
            hR = smplR >> 4;
            r2 = ((c1 * r1 + c2 * r2) >> 12) + hR * scaleR;
            ADX_CLIP16(r2);
            outL[0] = l2;
            outR[0] = r2;
            lL = adxdcd_nibble_table[smplL & 0xF];
            lR = adxdcd_nibble_table[smplR & 0xF];
            l1 = ((c1 * l2 + c2 * l1) >> 12) + lL * scaleL;
            ADX_CLIP16(l1);
            r1 = ((c1 * r2 + c2 * r1) >> 12) + lR * scaleR;
            ADX_CLIP16(r1);
            outL[1] = l1;
            outR[1] = r1;
            outL += 2;
            outR += 2;
        }
        data += ADX_BLK_BYTE;
    }
    dlyL[0] = l1;
    dlyL[1] = l2;
    dlyR[0] = r1;
    dlyR[1] = r2;
    return nblk;
}

s32 ADX_DecodeSte4(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                   s16 c1, s16 c2, s16* key, s16 km, s16 ka) {
    if (adxdcd_ste4_fallback_flag == 0) {
        return ADX_DecodeSte4AsSte(data, nblk, outL, dlyL, outR, dlyR, c1, c2, key, km, ka);
    } else {
        return ADX_DecodeSte4AsMono(data, nblk, outL, dlyL, outR, dlyR, c1, c2, key, km, ka);
    }
}
