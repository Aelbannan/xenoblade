#ifndef CRIWARE_ADX_AMP_H
#define CRIWARE_ADX_AMP_H

#include "libs/CriWare/src/adx/sj/sj.h"

/* Amplitude analysis of the decoded samples */
typedef struct ADXAMP {
    u8 field_0x00;         /* 0x00 */
    u8 stat;               /* 0x01 */
    s8 numChan;            /* 0x02 */
    SJ inSj[2];            /* 0x04 */
    SJ outSj[2];           /* 0x0C */
    u32 field_0x14[3];     /* 0x14 */
    s32 sfreq;             /* 0x20 */
    u32 field_0x24[2];     /* 0x24 */
    u32 field_0x2c;        /* 0x2C */
} ADXAMP;                  /* 0x30 */

void ADXAMP_Destroy(ADXAMP* amp);
void ADXAMP_Start(ADXAMP* amp);
void ADXAMP_Stop(ADXAMP* amp);
void ADXAMP_SetSfreq(ADXAMP* amp, s32 sfreq);

#endif
