#ifndef CRIWARE_ADX_DCD_H
#define CRIWARE_ADX_DCD_H

#include <types.h>

/* Readers for the ADX header.  They return a negative value when the header
 * is too short, too old or not an ADX header. */
void ADX_GetCoefficient(int highpass_frequency, int sample_rate, s16* coef1_ptr, s16* coef2_ptr);
int ADX_ScanInfoCode(const u16* codes, int size, u16* out);
int ADX_DecodeInfo(u8* info, int size, s16* ofst, s8* encoding, s8* bitPerSmpl,
                   s8* blkByte, s8* numChan, s32* sfreq, s32* totalSmpl, s32* blkSmpl);
int ADX_DecodeInfoExADPCM2(u8* info, int size, s16* cutoff);
int ADX_DecodeInfoExVer(u8* info, int size, u8* version, u8* flags);
int ADX_DecodeInfoExIdly(u8* info, int size, s16* dly1, s16* dly2);
int ADX_DecodeInfoExLoop(u8* info, int size, s32* insNsmpl, s16* numLoop,
                         s16* type, s32* startPos, s32* startOfst, s32* endPos, s32* endOfst);
int ADX_DecodeInfoAinf(u8* info, int size, s32* len, u8* id, s16* outVol, s16* pan);
int ADX_DecodeFooter(u8* info, int size, s16* len);

/* adx_dcd3.c: 1 = both channels get the mean */
extern s32 adx_decode_output_mono_flag;

/* adx_dcd5.c: decoders for blocks with encrypted scales.  They return the
 * number of blocks decoded. */
s32 ADX_DecodeMono4(s8* data, s32 nblk, s16* out, s16* dly,
                    s16 c1, s16 c2, s16* key, s16 km, s16 ka);
s32 ADX_DecodeSte4AsMono(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                         s16 c1, s16 c2, s16* key, s16 km, s16 ka);
s32 ADX_DecodeSte4AsSte(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                        s16 c1, s16 c2, s16* key, s16 km, s16 ka);
s32 ADX_DecodeSte4(s8* data, s32 nblk, s16* outL, s16* dlyL, s16* outR, s16* dlyR,
                   s16 c1, s16 c2, s16* key, s16 km, s16 ka);

#endif
